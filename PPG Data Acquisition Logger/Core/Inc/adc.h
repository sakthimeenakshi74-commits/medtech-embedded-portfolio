/*
 * adc.h
 *
 *  Created on: 13-Dec-2026
 *      Author: sakth
 */

#ifndef INC_ADC_H_
#define INC_ADC_H_
#include <stdint.h>

typedef enum{
	ADC_OK=0,
	ADC_ERR_TIMEOUT,
	ADC_ERR_PARAM
}ADCStatus_t;

bool ADCTimeoutCheck();
void ADC1_init(void);
ADCStatus_t ADC1_Read(uint16_t *raw);
int32_t ADC_RawToTempX10(uint16_t raw);
#endif /* INC_ADC_H_ */
