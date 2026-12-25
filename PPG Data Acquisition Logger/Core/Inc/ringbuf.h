/*
 * ringbuf.h
 *
 *  Created on: 07-Dec-2026
 *      Author: sakth
 */

#ifndef INC_RINGBUF_H_
#define INC_RINGBUF_H_
#include <stdint.h>
#include <stdbool.h>

#define BUF_SIZE 16U
#define BUF_MASK (BUF_SIZE-1U)

typedef struct{
	uint32_t ms;
	int16_t x,y,z;
	int16_t temp_x10;
	bool temp_ok;
}Sample_t;

typedef struct{
	Sample_t data[BUF_SIZE];
	volatile uint8_t head; //RingBuf_Push writes this
	volatile uint8_t tail; //RingBuf_Pop writes this;
	uint32_t dropped; // stores how many readings have been dropped while the buffer is full
}RingBuf_t;

void RingBuf_Init(RingBuf_t *rb);
bool RingBuf_Push(RingBuf_t *rb,const Sample_t *s);
bool RingBuf_Pop(RingBuf_t *rb, Sample_t *s);
bool RingBuf_IsEmpty(const RingBuf_t *rb);
bool RingBuf_IsFull(const RingBuf_t *rb);


#endif /* INC_RINGBUF_H_ */
