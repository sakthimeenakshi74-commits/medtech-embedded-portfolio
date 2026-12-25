/*
 * adc.c
 *
 *  Created on: 13-Dec-2026
 *      Author: sakthi
 */
#include <stdbool.h>
#include "adc.h"
#include "stm32f4xx.h"
extern uint32_t millis(void);

#define ADC_VREF_MV           3300U
#define ADC_FULL_SCALE        4095U
#define SENSOR_OFFSET_MV      500
#define ADC_TIMEOUT_MS        5U
#define ADC_SAMPLE_TIME_CODE  7U
#define ADCPRE                0U

//ADC Timeout check function
bool ADCTimeoutCheck(){
	uint32_t start=millis();
	while(!(ADC1->SR & ADC_SR_EOC)){
		if(millis()-start >= ADC_TIMEOUT_MS){
			return true;
		}
	}
	return false;
}

void ADC1_init(void){
	//enable the GPIOA and ADC1 clocks
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
	//PA1 to analog (clear the field, then set both bits)
	GPIOA->MODER &= ~(GPIO_MODER_MODE1_Msk);
	GPIOA->MODER |= (GPIO_MODER_MODE1);
	ADC->CCR &= ~(ADC_CCR_ADCPRE);//ADC prescaler in ADC->CCR
	//CR1.RES = 12-bit; CR2: single conversion, right aligned
	ADC1->CR1 &= ~(ADC_CR1_RES);
	ADC1->CR2 &= ~(ADC_CR2_CONT_Msk);
	ADC1->CR2 &= ~(ADC_CR2_ALIGN_Msk);
	//SMPR2 sample time for channel 1
	ADC1->SMPR2 &= ~(ADC_SMPR2_SMP1);
	ADC1->SMPR2 |= (ADC_SAMPLE_TIME_CODE<<ADC_SMPR2_SMP1_Pos);
	//SMPR2 sample time for channel 1
	ADC1->SQR3 &= ~(ADC_SQR3_SQ1_Msk);
	//SQR3 first channel = 1, SQR1.L = 0
	ADC1->SQR3 |= (1U << ADC_SQR3_SQ1_Pos);
	ADC1->SQR1 &= ~(ADC_SQR1_L_Msk);
	//ADON, then a short delay for stabilization
	ADC1->CR2 |= ADC_CR2_ADON;
	uint32_t start=0;
	start=millis();
	while(millis()-start<=10U){

	}
}

ADCStatus_t ADC1_Read(uint16_t *raw){
	if(raw==NULL){
		return ADC_ERR_PARAM;
	}
	//SWSTART, wait EOC with timeout, *raw = (uint16_t)ADC1->DR
	ADC1->SR &= ~(ADC_SR_EOC);
	ADC1->CR2 |= ADC_CR2_SWSTART;
	if(ADCTimeoutCheck()){
		return ADC_ERR_TIMEOUT;
	}
	*raw=(uint16_t)ADC1->DR;
	return ADC_OK;
}

int32_t ADC_RawToTempX10(uint16_t raw){
	//mV with a 32-bit cast, then subtract the offset
	int32_t mV  = ((int32_t)raw * (int32_t)ADC_VREF_MV) /(int32_t)ADC_FULL_SCALE ;
	return (mV-SENSOR_OFFSET_MV);
}
