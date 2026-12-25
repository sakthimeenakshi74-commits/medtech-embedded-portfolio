/*
 * mpu6050.c
 *
 *  Created on: 06-Dec-2026
 *      Author: sakth
 */

#include "mpu6050.h"

I2C_Status_t MPU6050_init(void){
	uint8_t who_am_i=0;
	I2C_Status_t status;

	//Read WHO_AM_I (0x75)
	status=I2CReadByte(MPU6050_ADDR,MPU6050_REG_WHOAMI,&who_am_i);
	if(status!=I2C_OK){
		return status;
	}

	//Verify chip ID matches 0x68
	if(who_am_i!=0x68U){
		return 	I2C_DEVICE_ERROR;
	}

	//Wake up sensor by writing 0x00 to PWR_MGMT_1 (0x6B)
	status=I2CWriteByte(MPU6050_ADDR,MPU6050_REG_PWR1,0x00U);
	return status;
}

I2C_Status_t MPU6050_ReadAccel(MPU6050_Accel_t *accel){
	uint8_t raw[6];
	I2C_Status_t status;

	for(int i=0;i<6;i++){
		status = I2CReadByte(MPU6050_ADDR, (uint8_t)(MPU6050_REG_ACCEL_X + i), &raw[i]);
		if(status!=I2C_OK){
			return status;
		}
	}
	accel->x = (int16_t)(((int16_t) raw[0]<<8)|raw[1]);
	accel->y = (int16_t)(((int16_t) raw[2]<<8)|raw[3]);
	accel->z = (int16_t)(((int16_t) raw[4]<<8)|raw[5]);
	return I2C_OK;
}
