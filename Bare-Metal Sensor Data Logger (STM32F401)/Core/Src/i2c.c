/*
 * i2c.c
 *
 *  Created on: 06-Dec-2026
 *      Author: sakth
 */

#include"i2c.h"
#include "stm32f4xx.h"

extern uint32_t millis(void);

#define TIME_OUT_MS 10U

void I2C_init(void){

	//Enable GPIOB and I2C1 clocks in RCC (AHB1ENR, APB1ENR)
	RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

	//Configure PB6 (SCL) and PB7 (SDA)
	GPIOB->MODER &= ~(GPIO_MODER_MODE6_Msk | GPIO_MODER_MODE7_Msk);
	GPIOB->MODER |= (GPIO_MODER_MODE6_1 | GPIO_MODER_MODE7_1);// Alternate Function mode (MODER = 10)
	GPIOB->OTYPER |=(GPIO_OTYPER_OT6 | GPIO_OTYPER_OT7);//Open-drain output type (OTYPER = 1)
	GPIOB->PUPDR &= ~(GPIO_PUPDR_PUPD6_Msk | GPIO_PUPDR_PUPD7_Msk);
	GPIOB->PUPDR |= (GPIO_PUPDR_PUPD6_0 | GPIO_PUPDR_PUPD7_0);//Internal pull-up enabled (PUPDR = 01)
	GPIOB->AFR[0] &= ~(GPIO_AFRL_AFSEL6_Msk | GPIO_AFRL_AFSEL7_Msk);
	GPIOB->AFR[0] |= ((4<<GPIO_AFRL_AFSEL6_Pos) | (4<<GPIO_AFRL_AFSEL7_Pos));//AF4 selected in AFR[0]

	//Configure I2C1 timing (16 MHz APB1 -> 100 kHz Standard Mode)
	I2C1->CR2 = 16;
	I2C1->CCR =80;
	I2C1->TRISE = 17;

	//Enable ACK bit in CR1, then enable peripheral (PE = 1) last
	I2C1->CR1 |= I2C_CR1_ACK;
	I2C1->CR1 |= I2C_CR1_PE;
}

I2C_Status_t I2CWriteByte(uint8_t dev,uint8_t reg,uint8_t val){
	uint32_t start = millis();
	while(I2C1->SR2 & I2C_SR2_BUSY){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}

	//Generate START (CR1_START) and wait for SB flag (with timeout)
	//On timeout: set STOP and return I2C_TIMEOUT
	I2C1->CR1 |= I2C_CR1_START;
	start= millis();
	while(!(I2C1->SR1 & I2C_SR1_SB)){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}
	I2C1->DR = (dev<<1)|0;//Send 7-bit address + Write bit (dev << 1) into DR
	start= millis();
	while(!(I2C1->SR1 & (I2C_SR1_ADDR | I2C_SR1_AF))){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}

	//If AF set: clear AF, set STOP, return I2C_NACK
	if(I2C1->SR1 & I2C_SR1_AF){
		I2C1->SR1 &= ~(I2C_SR1_AF_Msk);
		I2C1->CR1 |= I2C_CR1_STOP;
		return I2C_NACK;
	}

	//Clear ADDR by reading SR1 then SR2
	(void)I2C1->SR1;
	(void)I2C1->SR2;

	//Wait for TXE, write 'reg' to DR (check AF / timeout)
	start= millis();
	while(!(I2C1->SR1 & (I2C_SR1_TXE | I2C_SR1_AF))){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}
	if(I2C1->SR1 & I2C_SR1_AF){
		I2C1->SR1 &= ~(I2C_SR1_AF_Msk);
		I2C1->CR1 |= I2C_CR1_STOP;
		return I2C_NACK;
	}
	I2C1->DR = reg;

	// Wait for TXE, write 'val' to DR (check AF / timeout)
	start= millis();
	while(!(I2C1->SR1 & (I2C_SR1_TXE | I2C_SR1_AF))){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}
	if(I2C1->SR1 & I2C_SR1_AF){
		I2C1->SR1 &= ~(I2C_SR1_AF_Msk);
		I2C1->CR1 |= I2C_CR1_STOP;
		return I2C_NACK;
	}
	I2C1->DR = val;

	//Wait for BTF (byte transfer finished) with timeout
	start = millis();
	while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_AF))){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}

	//Generate STOP condition (CR1_STOP) and return I2C_OK
	I2C1->CR1 |=I2C_CR1_STOP;
	return I2C_OK;
}

I2C_Status_t I2CReadByte(uint8_t dev,uint8_t reg,uint8_t *out){

	uint32_t start;
	//Generate START, wait for SB (with timeout)
	I2C1->CR1 |= I2C_CR1_START;
	start= millis();
	while(!(I2C1->SR1 & I2C_SR1_SB)){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}

	//Send (dev << 1) | 0 (Write), wait for ADDR (handle NACK/timeout), clear ADDR
	I2C1->DR = (dev<<1)|0;//Send 7-bit address + Write bit (dev << 1) into DR
	start= millis();
	while(!(I2C1->SR1 & (I2C_SR1_ADDR| I2C_SR1_AF))){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}

	//If AF set: clear AF, set STOP, return I2C_NACK
	if(I2C1->SR1 & I2C_SR1_AF){
		I2C1->SR1 &= ~(I2C_SR1_AF_Msk);
		I2C1->CR1 |= I2C_CR1_STOP;
		return I2C_NACK;
	}

	//Clear ADDR by reading SR1 then SR2
	(void)I2C1->SR1;
	(void)I2C1->SR2;

	//Wait for TXE, send 'reg', wait for BTF (handle NACK/timeout)
	start= millis();
	while(!(I2C1->SR1 & (I2C_SR1_TXE | I2C_SR1_AF))){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}
	if(I2C1->SR1 & I2C_SR1_AF){
		I2C1->SR1 &= ~(I2C_SR1_AF_Msk);
		I2C1->CR1 |= I2C_CR1_STOP;
		return I2C_NACK;
	}
	I2C1->DR = reg;
	//Wait for BTF (byte transfer finished) with timeout
	start = millis();
	while(!(I2C1->SR1 & (I2C_SR1_BTF | I2C_SR1_AF))){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}

	//Generate Repeated START (CR1_START), wait for SB (with timeout)
	//Generate START, wait for SB (with timeout)
	I2C1->CR1 |= I2C_CR1_START;
	start= millis();
	while(!(I2C1->SR1 & I2C_SR1_SB)){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}

	//Send (dev << 1) | 1 (Read), wait for ADDR (handle NACK/timeout)
	I2C1->DR = (dev<<1)|1;//Send 7-bit address + Write bit (dev << 1) into DR
	start= millis();
	while(!(I2C1->SR1 & (I2C_SR1_ADDR | I2C_SR1_AF))){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			return I2C_TIMEOUT;
		}
	}

	//If AF set: clear AF, set STOP, return I2C_NACK
	if(I2C1->SR1 & I2C_SR1_AF){
		I2C1->SR1 &= ~(I2C_SR1_AF_Msk);
		I2C1->CR1 |= I2C_CR1_STOP;
		return I2C_NACK;
	}

	//CRITICAL SINGLE-BYTE SEQUENCE
	I2C1->CR1 &= ~(I2C_CR1_ACK); // Clear ACK bit in CR1 BEFORE clearing ADDR
	//Clear ADDR by reading SR1 then SR2
	(void)I2C1->SR1;
	(void)I2C1->SR2;
	I2C1->CR1 |= (I2C_CR1_STOP);//Set STOP bit in CR1 immediately after clearing ADDR

	//Wait for RXNE flag (with timeout)
	start= millis();
	while(!(I2C1->SR1 & I2C_SR1_RXNE)){
		if(millis()-start >= TIME_OUT_MS){
			I2C1->CR1 |= I2C_CR1_STOP;
			I2C1->CR1 |= (I2C_CR1_ACK);
			return I2C_TIMEOUT;
		}
	}

	//Read received byte from DR into *out
	*out=I2C1->DR;

	//Re-enable ACK bit in CR1 for future transfers
	I2C1->CR1 |= (I2C_CR1_ACK);
	return I2C_OK;
}
