#ifndef CRITICAL_SELECTION_H
#define CRITICAL_SELECTION_H
#include <stdint.h>

void Enter_Critical(void);

void Exit_Critical(void);

uint8_t Is_Interupt_Enable(void);

#endif
