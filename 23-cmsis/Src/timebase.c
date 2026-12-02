#include "timebase.h"
#include "stm32f4xx.h"

volatile uint32_t ms_ticks = 0;

void SysTick_Handler(void) {
	ms_ticks++;
}

void systick_init(void) {
	SysTick->LOAD = 16000 - 1;
	SysTick->VAL = 0;
	SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_CLKSOURCE_Msk;
}

void delay_ms(uint32_t ms)
{
	uint32_t start_ticks = ms_ticks;
	while ((ms_ticks - start_ticks) < ms);
}
