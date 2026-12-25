/*
 * ringbuf.c
 *
 *  Created on: 07-Dec-2026
 *      Author: sakth
 */


#include "ringbuf.h"

//head, tail, dropped = 0
void RingBuf_Init(RingBuf_t *rb){
	rb->head=0;
	rb->tail=0;
	rb->dropped=0;
}

//return true if the buffer is empty
bool RingBuf_IsEmpty(const RingBuf_t *rb){
	return (rb->head == rb->tail);
}

// return true if buffer is full using mask
bool RingBuf_IsFull(const RingBuf_t *rb){
	return (((rb->head +1)& (BUF_SIZE-1))==rb->tail);
}

/*if full -> dropped++ and return false
else write data first, then advance head, return true*/
bool RingBuf_Push(RingBuf_t *rb,const Sample_t *s){
	if(RingBuf_IsFull(rb)){
		rb->dropped++;
		return false;
	}
	else{
		rb->data[rb->head]=*s;
		rb->head=(rb->head +1) & (BUF_SIZE-1);
		return true;
	}
}

/*if empty return false
  else copy data[tail] to *out, then advance tail, return true*/
bool RingBuf_Pop(RingBuf_t *rb, Sample_t *s){
	if(RingBuf_IsEmpty(rb)){
		return false;
	}
	else{
		*s=rb->data[rb->tail];
		rb->tail=(rb->tail+1) & (BUF_SIZE-1);
		return true;
	}
}
