#define MICRO_EVENT_IMPLEMENTATION
#include "micro_event.h"
#include "stm32f10x.h"
#include "Board.h"
#include "DWT_driver.h"

static uint8_t led_state;
static uint32_t time[1000];
static uint32_t start;
static uint32_t elapsed;
static uint16_t idx=0;

void sub_handler(const event_t* evt,void* context){
	if(led_state==0){
		GPIO_SetBits(BSP_LED0_GPIO_PORT,BSP_LED0_GPIO_PIN);
		elapsed = AL_DWT_GetCycles() - start;
		led_state=1;
	}else{
		GPIO_ResetBits(BSP_LED0_GPIO_PORT,BSP_LED0_GPIO_PIN);
		elapsed = AL_DWT_GetCycles() - start;
		led_state=0;
	}
	if(idx<1000){
		time[idx++]=elapsed;
	}
	(void)context;
	(void)evt;
}

void TIM2_IRQHandler(void){
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET){
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
		start = AL_DWT_GetCycles();
		Event_publish(NORMAL_EVT_0,NULL);
    }
}

int main(){
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);

	AL_DWT_Init();

	RCC_APB2PeriphClockCmd(BSP_LED0_GPIO_CLK,ENABLE);
	GPIO_InitTypeDef gpio;
	gpio.GPIO_Mode = GPIO_Mode_Out_PP;
	gpio.GPIO_Pin = BSP_LED0_GPIO_PIN;
	gpio.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(BSP_LED0_GPIO_PORT,&gpio);
	GPIO_ResetBits(BSP_LED0_GPIO_PORT,BSP_LED0_GPIO_PIN);

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

	TIM_TimeBaseInitTypeDef tim;
	tim.TIM_ClockDivision = TIM_CKD_DIV1;
	tim.TIM_CounterMode = TIM_CounterMode_Up;
	tim.TIM_Period = 7200 - 1;
	tim.TIM_Prescaler = 100 - 1;
	tim.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM2,&tim);

	NVIC_InitTypeDef nvic;
	nvic.NVIC_IRQChannel = TIM2_IRQn;
	nvic.NVIC_IRQChannelCmd = ENABLE;
	nvic.NVIC_IRQChannelPreemptionPriority = 0;
	nvic.NVIC_IRQChannelSubPriority = 0;
	NVIC_Init(&nvic);
	Framework_init();
	Subscriber_publish(NORMAL_EVT_0,sub_handler,NULL,0);

	TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
	TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
	TIM_Cmd(TIM2,ENABLE);
	while(1){
		Framework_Step();
	}
}
