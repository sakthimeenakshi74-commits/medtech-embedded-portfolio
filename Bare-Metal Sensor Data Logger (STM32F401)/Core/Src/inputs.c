/*
 * inputs.c
 *
 *  Created on: 14-Dec-2026
 *      Author: sakth
 */

#include "inputs.h"
#include "stm32f4xx.h"
#include "timebase.h"

#define DEBOUNCE_MS 		50U
#define BUTTON_PIN  		0U
#define LED_PIN     		13U
#define EXTI0_IRQ_PRIORITY  2U
#define USART2_IRQ_PRIORITY 3U

volatile bool button_event = false;
volatile bool rx_flag = false;
volatile uint8_t rx_byte = 0U;
volatile uint32_t rx_overrun_count = 0U;

void Button_Init(void){
	//Enable GPIOA (button), GPIOC (LED), and SYSCFG (EXTI routing) clocks
	RCC->AHB1ENR |= (RCC_AHB1ENR_GPIOAEN |RCC_AHB1ENR_GPIOCEN);
	RCC->APB2ENR |= (RCC_APB2ENR_SYSCFGEN);
	// Configure PA0 as Input (00) with Pull-Up (01) for active-low button
	GPIOA->MODER &= ~(GPIO_MODER_MODE0_Msk);
	GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPD0_Msk);
	GPIOA->PUPDR |= (GPIO_PUPDR_PUPD0_0);
	//Configure PC13 as General Purpose Output (01), active-low LED ON initially
	GPIOC->MODER &= ~(GPIO_MODER_MODE13_Msk);
	GPIOC->MODER |= (GPIO_MODER_MODE13_0);
	GPIOC->BSRR = GPIO_BSRR_BR13;
	//Route PA0 to EXTI0 in SYSCFG_EXTICR1 (EXTICR[0] bits [3:0] = 0000)
	SYSCFG->EXTICR[0] &= ~(SYSCFG_EXTICR1_EXTI0_Msk);
	//Configure EXTI0: falling-edge trigger, unmask interrupt line
	EXTI->FTSR |= EXTI_FTSR_TR0;
	EXTI->RTSR &= ~(EXTI_RTSR_TR0_Msk);
	EXTI->IMR |=(EXTI_IMR_IM0);
	//set EXTI0_IRQn priority to 3 and enable it in NVIC
	NVIC_SetPriority(EXTI0_IRQn,EXTI0_IRQ_PRIORITY);
	NVIC_EnableIRQ(EXTI0_IRQn);
}

void UART2_EnableRxInterrupt(void){
	USART2->CR1 |= USART_CR1_RXNEIE;  //enable RXNE interrupt in USART2->CR1
	//set USART2_IRQn priority to 3 and enable it in NVIC
	NVIC_SetPriority(USART2_IRQn,USART2_IRQ_PRIORITY);
	NVIC_EnableIRQ(USART2_IRQn);
}

void EXTI0_IRQHandler(void){
	if(EXTI->PR & EXTI_PR_PR0){  //check if EXTI->PR bit 0 is set
		EXTI->PR = EXTI_PR_PR0; //clear pending flag with write-1-to-clear (EXTI->PR = EXTI_PR_PR0)
		static uint32_t lastPressMs = (uint32_t)(0U-DEBOUNCE_MS); // track static last_press_ms (init so press at t < 50 ms isn't rejected)
		//get millis(); if (now - last_press_ms) >= DEBOUNCE_MS, update last_press_ms and set button_event = true
		uint32_t now=millis();
		if(now-lastPressMs>=DEBOUNCE_MS){
			lastPressMs=now;
			button_event=true;
		}
	}
}

void USART2_IRQHandler(void){
	uint32_t sr=USART2->SR;  //read USART2->SR into a local variable
	if(sr & (USART_SR_RXNE | USART_SR_ORE)){ //if RXNE or ORE is set, read (uint8_t)USART2->DR into local byte (clears both flags)
		uint8_t b= (uint8_t)USART2->DR;
		if(!(sr & USART_SR_ORE)){  //if ORE was not set, store byte in rx_byte and set rx_flag = true
			rx_byte=b;
			rx_flag=true;
		}
		else{  //else increment rx_overrun_count
			rx_overrun_count++;
		}
	}
}
