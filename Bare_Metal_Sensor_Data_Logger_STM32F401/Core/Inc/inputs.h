/*
 * inputs.h
 *
 *  Created on: 14-Dec-2026
 *      Author: sakth
 */

#ifndef INC_INPUTS_H_
#define INC_INPUTS_H_

#include <stdbool.h>
#include <stdint.h>

/* Command characters */
#define CMD_START           'S'
#define CMD_PAUSE           'P'
#define CMD_STATUS          '?'

extern volatile bool button_event;
extern volatile bool rx_flag;
extern volatile uint8_t rx_byte;
extern volatile uint32_t rx_overrun_count;

void Button_Init(void);
void UART2_EnableRxInterrupt(void);

#endif /* INC_INPUTS_H_ */
