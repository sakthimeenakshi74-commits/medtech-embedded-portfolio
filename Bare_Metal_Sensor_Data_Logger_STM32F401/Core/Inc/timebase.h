/* timebase.h */
#ifndef TIMEBASE_H
#define TIMEBASE_H
#include <stdint.h>
#include <stdbool.h>

void     TimeBase_Init(void);
uint32_t millis(void);
extern volatile bool sample_flag;

#endif
