/*
 * mpu6050.h
 *
 *  Created on: 06-Dec-2026
 *      Author: sakth
 */

#ifndef INC_MPU6050_H_
#define INC_MPU6050_H_

#include <stdint.h>
#include "i2c.h"

#define MPU6050_ADDR        0x68U
#define MPU6050_REG_WHOAMI  0x75U
#define MPU6050_REG_PWR1    0x6BU
#define MPU6050_REG_ACCEL_X 0x3BU

typedef struct{
	int16_t x;
	int16_t y;
	int16_t z;
}MPU6050_Accel_t;

I2C_Status_t MPU6050_init(void);
I2C_Status_t MPU6050_ReadAccel(MPU6050_Accel_t *accel);

#endif /* INC_MPU6050_H_ */
