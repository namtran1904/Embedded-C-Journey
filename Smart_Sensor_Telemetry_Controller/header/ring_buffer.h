#ifndef RING_BUFFER_H
#define RING_BUFFER_H
#include <stdint.h>

typedef struct {
  volatile uint8_t *buffer;
  volatile uint32_t head;
  volatile uint32_t tail;
  volatile uint32_t capacity;
  volatile uint32_t count;
} Ring_Buffer_t;

void Ring_Buffer_Init(Ring_Buffer_t *rb, uint8_t *storage, uint32_t capacity);

uint8_t Buffer_Push(Ring_Buffer_t *rb, uint8_t data);

uint8_t Buffer_Pop(Ring_Buffer_t *rb, uint8_t *data);
#endif
