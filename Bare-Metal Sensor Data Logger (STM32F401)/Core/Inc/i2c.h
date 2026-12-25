/*
 * i2c.h
 *
 *  Created on: 06-Dec-2026
 *      Author: sakth
 */

#ifndef INC_I2C_H_
#define INC_I2C_H_

#include <stdint.h>

typedef enum{
	I2C_OK=1,
	I2C_TIMEOUT,
	I2C_NACK,
	I2C_DEVICE_ERROR
}I2C_Status_t;

void I2C_init(void);
I2C_Status_t I2CWriteByte(uint8_t dev,uint8_t reg,uint8_t val);
I2C_Status_t I2CReadByte(uint8_t dev,uint8_t reg,uint8_t *out);

#endif /* INC_I2C_H_ */
