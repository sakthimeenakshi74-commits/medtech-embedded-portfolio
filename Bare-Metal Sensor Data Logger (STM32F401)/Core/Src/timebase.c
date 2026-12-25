/* timebase.c */
#include "stm32f4xx.h"
#include "timebase.h"

#define TIM_CLK_HZ   16000000U
#define TICK_HZ      1000U
#define TIM2_PSC 15U
#define TIM2_ARR 999U
#define SAMPLE_PERIOD_MS  10U

/* Since the value changes inside ISR indicating the compiler not to optimize the value */
static volatile uint32_t tickCount = 0U;
static volatile uint32_t system_ms = 0U;

volatile bool sample_flag=false; // declared as volatile because the ISR may change the value at any time
void TimeBase_Init(void){
	RCC->APB1ENR  |= RCC_APB1ENR_TIM2EN;
	TIM2->PSC = TIM2_PSC;
	TIM2->ARR= TIM2_ARR;
	TIM2->EGR |= TIM_EGR_UG;
	TIM2->SR &= ~TIM_SR_UIF;
	TIM2->DIER |= TIM_DIER_UIE;
	NVIC_SetPriority(TIM2_IRQn,2);
	NVIC_EnableIRQ(TIM2_IRQn);
	TIM2->CR1 |= TIM_CR1_CEN;
}
/*count ticks; every SAMPLE_PERIOD_MS (10) set sample_flag = true
and reset the counter.*/
void TIM2_IRQHandler(void){
	if(TIM2->SR & TIM_SR_UIF){
		TIM2->SR &= ~TIM_SR_UIF;
		system_ms++;
		tickCount++;
		if(tickCount>=10){
			sample_flag=true;
			tickCount=0;
		}
	}
}

uint32_t millis(void){
	return system_ms;
}
