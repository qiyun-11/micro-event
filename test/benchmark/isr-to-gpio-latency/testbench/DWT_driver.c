#include "stm32f10x.h"
#include "DWT_driver.h"

/* 老版CMSIS的core_cm3.h没有DWT寄存器定义,这里按ARMv7-M架构固定地址直接访问 */
#define DWT_CTRL            (*(volatile uint32_t *)0xE0001000u)
#define DWT_CYCCNT          (*(volatile uint32_t *)0xE0001004u)
#define DEMCR               (*(volatile uint32_t *)0xE000EDFCu)
#define DWT_CTRL_CYCCNTENA  (1u << 0)
#define DEMCR_TRCENA        (1u << 24)

/* 自检结果缓存: 0=未检测 1=可用 2=不可用(检测过,失败) */
static uint8_t s_dwt_state = 0;

/* 使能并实证一次:回读使能位 + 确认计数器真的在走 */
static uint8_t dwt_try_enable(void){
	uint32_t t0;

	DEMCR |= DEMCR_TRCENA;             /* 打开DWT总开关 */
	__DSB(); __ISB();                  /* 关键:确保TRCENA生效后再碰DWT寄存器,否则写入可能被丢 */
	DWT_CYCCNT = 0;                    /* 清零(须在使能前) */
	__DSB();
	DWT_CTRL |= DWT_CTRL_CYCCNTENA;    /* 开计数 */
	__DSB(); __ISB();

	if((DWT_CTRL & DWT_CTRL_CYCCNTENA) == 0){
		return 0;                      /* 使能位没写进去 */
	}
	t0 = DWT_CYCCNT;
	for(volatile uint32_t i = 0;i < 200;i++){;}   /* 空转千余周期给计数器时间 */
	if(DWT_CYCCNT == t0){
		return 0;                      /* 计数器没有走:芯片脱机下DWT不可用 */
	}
	return 1;
}

/* 幂等:首次调用做使能+自检(失败自动重试一轮),结果缓存;返回1可用/0不可用 */
uint8_t AL_DWT_EnsureInit(void){
	if(s_dwt_state == 0){
		s_dwt_state = dwt_try_enable() ? 1 : 2;
		if(s_dwt_state == 2){
			(void)DWT_CTRL;            /* 个别内核首次访问DWT才"醒",读一次再试 */
			s_dwt_state = dwt_try_enable() ? 1 : 2;
		}
	}
	return (s_dwt_state == 1);
}

uint8_t AL_DWT_Available(void){
	return AL_DWT_EnsureInit();
}

void AL_DWT_Init(void){
	(void)AL_DWT_EnsureInit();
}

uint32_t AL_DWT_GetCycles(void){
	return DWT_CYCCNT;
}

uint32_t AL_DWT_ElapsedUs(uint32_t start_cycles){
	return (DWT_CYCCNT - start_cycles) / (SystemCoreClock / 1000000U);
}
