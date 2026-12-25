#ifndef UART_H
#define UART_H

#include<stdint.h>

typedef enum{
	UART_OK=0,
	UART_ERR_TIMEOUT
}UART_Status_t;

void UART2_init(void);
UART_Status_t UART_WriteByte(uint8_t ch);
UART_Status_t UART2_WriteString(const char *str);
UART_Status_t UART2_WriteInt(uint32_t val);
UART_Status_t UART2_WriteSignedInt(int32_t val);


#endif
