#include "ring_buffer.h"
#include <stdint.h>
#include <stdio.h>

void Ring_Buffer_Init(Ring_Buffer_t *rb, uint8_t *storage, uint32_t capacity) {
  rb->buffer = storage;
  rb->capacity = capacity;
  rb->head = 0;
  rb->tail = 0;
  rb->count = 0;
}

uint8_t Buffer_Push(Ring_Buffer_t *rb, uint8_t data) {
  if (rb->count == rb->capacity) {
    return 0;
  } else {
    rb->buffer[rb->head] = data;
    rb->head = (rb->head + 1) % rb->capacity;
    rb->count += 1;
  }
  return 1;
}

uint8_t Buffer_Pop(Ring_Buffer_t *rb, uint8_t *data) {
  if (rb->count == 0) {
    return 0;
  } else {
    *data = rb->buffer[rb->tail];
    rb->tail = (rb->tail + 1) % rb->capacity;
    rb->count -= 1;
  }
  return 1;
}
