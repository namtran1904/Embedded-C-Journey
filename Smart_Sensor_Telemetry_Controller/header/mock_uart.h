#ifndef MOCK_UART_H
#define MOCK_UART_H
#include "ring_buffer.h"
#include <stdint.h>

#define RXNE_BIT_POS 5U
#define SET_RXNE_FLAG (0x01UL << RXNE_BIT_POS)

typedef struct {
  volatile uint32_t ISR;
  volatile uint32_t RDR;
} UART_TypeDef_t;

uint8_t UART_Init(Ring_Buffer_t *rb);

void UART_Receive_Byte(uint8_t data);
#endif
