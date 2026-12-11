#ifndef __DWT_DRIVER_H
#define __DWT_DRIVER_H
#include <stdint.h>

/* DWT周期计数器(Cortex-M3内核自带,主频自由跑,72MHz下32位回绕约59.6s)
 * 注意:个别芯片/克隆片在无调试器时DWT不计数,本驱动带自检:
 * 调用 AL_DWT_EnsureInit/AL_DWT_Available 若返回0,说明该芯片脱机不可用,
 * 请改用其它计时手段,不要死等计数器 */
uint8_t AL_DWT_EnsureInit(void);                   /* 幂等:使能+自检,返回1可用/0不可用 */
uint8_t AL_DWT_Available(void);                    /* 同上(语义别名,判断时用它更直观) */
void AL_DWT_Init(void);                            /* 兼容旧名,内部走EnsureInit */
uint32_t AL_DWT_GetCycles(void);                   /* 读当前周期数(须先Available==1) */
uint32_t AL_DWT_ElapsedUs(uint32_t start_cycles);  /* 距某次读数的微秒数(无符号差值自动处理回绕) */

#endif
