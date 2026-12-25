#include "stm32f4xx.h"
#include "uart.h"
#include "timebase.h"
#include <stdio.h>

#define APB1_CLK_HZ 16000000U
#define UART_BAUD_RATE 115200U
#define UART_TIMEOUT_MS 10U
#define UART2_BRR_VALUE 139

#define REG_MODIFY(REG,MASK,VALUE) (REG= ((REG) & ~(MASK)) |(VALUE))

static UART_Status_t wait_flag(volatile uint32_t *reg,uint32_t mask,int want){
	uint32_t start=millis();
	while(1){
		int set=((*reg & mask)!=0) ? 1: 0;
		if(set == want){
			return UART_OK;
		}
		if(millis()-start >=UART_TIMEOUT_MS){
			return UART_ERR_TIMEOUT;
		}
	}
}

void UART2_init(void){
	RCC->AHB1ENR |=RCC_AHB1ENR_GPIOAEN;
	RCC->APB1ENR |=RCC_APB1ENR_USART2EN;
	GPIOA->MODER &= ~GPIO_MODER_MODE2;
	GPIOA->MODER |= GPIO_MODER_MODE2_1;
	GPIOA->MODER &= ~GPIO_MODER_MODE3;
	GPIOA->MODER |= GPIO_MODER_MODE3_1;
	GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2_Msk|GPIO_AFRL_AFSEL3_Msk);
	GPIOA->AFR[0] |= ((7<<GPIO_AFRL_AFSEL2_Pos)| (7<<GPIO_AFRL_AFSEL3_Pos));
	USART2->CR1 &= ~USART_CR1_UE;
	USART2->BRR = UART2_BRR_VALUE;
	USART2->CR1 |= USART_CR1_TE;
	USART2->CR1 |= USART_CR1_RE;
	USART2->CR1 |= USART_CR1_UE;
}

UART_Status_t UART2_WriteByte(uint8_t ch){
	if(wait_flag(&USART2->SR,USART_SR_TXE,1)!=UART_OK){
		return UART_ERR_TIMEOUT;
	}
	USART2->DR = ch;
	return UART_OK;
}

UART_Status_t UART2_WriteString(const char *str){
	UART_Status_t status;
	while(*str!='\0'){
		status=UART2_WriteByte((uint8_t)*str++);
		if(status!=UART_OK){
			return status;
		}
	}
	return UART_OK;
}

UART_Status_t  UART2_WriteInt(uint32_t val){
	char buf[12];
	snprintf(buf,sizeof(buf),"%lu",(unsigned long)(val));
	return UART2_WriteString(buf);
}

UART_Status_t UART2_WriteSignedInt(int32_t val) {
    char buf[12];
    snprintf(buf, sizeof(buf), "%ld", (long)val);
    return UART2_WriteString(buf);
}
