#include "stm32f10x.h"
#include "Board.h"
#include "DWT_driver.h"

enum { SAMPLE_COUNT = 1000 };

static volatile uint8_t pending;
static volatile uint32_t start;
static uint8_t led_state;
static volatile uint32_t time[SAMPLE_COUNT];
static volatile uint16_t idx;
static volatile uint64_t systick_counter_ms;

void SysTick_Handler(void)
{
    ++systick_counter_ms;
}

void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET) {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        start = AL_DWT_GetCycles();
        pending = 1U;
    }
}

int main(void)
{
    GPIO_InitTypeDef gpio;
    TIM_TimeBaseInitTypeDef tim;
    NVIC_InitTypeDef nvic;

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    AL_DWT_Init();

    RCC_APB2PeriphClockCmd(BSP_LED0_GPIO_CLK, ENABLE);
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Pin = BSP_LED0_GPIO_PIN;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(BSP_LED0_GPIO_PORT, &gpio);
    GPIO_ResetBits(BSP_LED0_GPIO_PORT, BSP_LED0_GPIO_PIN);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    tim.TIM_ClockDivision = TIM_CKD_DIV1;
    tim.TIM_CounterMode = TIM_CounterMode_Up;
    tim.TIM_Period = 7200 - 1;
    tim.TIM_Prescaler = 100 - 1;
    tim.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &tim);

    nvic.NVIC_IRQChannel = TIM2_IRQn;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    nvic.NVIC_IRQChannelPreemptionPriority = 0;
    nvic.NVIC_IRQChannelSubPriority = 0;
    NVIC_Init(&nvic);

    /* Keep the same 1 ms interrupt load as the framework benchmark. */
    SystemCoreClockUpdate();
    if (SysTick_Config(SystemCoreClock / 1000U) != 0U) {
        for (;;) {
        }
    }

    TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
    TIM_Cmd(TIM2, ENABLE);

    for (;;) {
        uint32_t primask;
        uint32_t event_start;
        uint32_t elapsed;
        uint16_t sample_index;

        if (pending == 0U) {
            continue;
        }

        /* Take the timestamp and clear the flag as one operation. */
        primask = __get_PRIMASK();
        __disable_irq();
        event_start = start;
        pending = 0U;
        __set_PRIMASK(primask);

        if (led_state == 0U) {
            GPIO_SetBits(BSP_LED0_GPIO_PORT, BSP_LED0_GPIO_PIN);
            elapsed = AL_DWT_GetCycles() - event_start;
            led_state = 1U;
        } else {
            GPIO_ResetBits(BSP_LED0_GPIO_PORT, BSP_LED0_GPIO_PIN);
            elapsed = AL_DWT_GetCycles() - event_start;
            led_state = 0U;
        }

        sample_index = idx;
        if (sample_index < SAMPLE_COUNT) {
            time[sample_index] = elapsed;
            idx = sample_index + 1U;
        }
    }
}
