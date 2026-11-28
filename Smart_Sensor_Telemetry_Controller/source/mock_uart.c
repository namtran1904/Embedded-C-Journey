#include "mock_uart.h"
#include "critical_section.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t MOCK_USART_RAM[2] = {0};
#define USART2 ((UART_TypeDef_t *)MOCK_USART_RAM)

static Ring_Buffer_t *ring_buffer = NULL;

uint8_t UART_Init(Ring_Buffer_t *rb) {
  if (rb == NULL) {
    return 0;
  } else {
    ring_buffer = rb;
    USART2->ISR = 0;
    USART2->RDR = 0;
  }
  return 1;
}

static uint8_t UART_IRQHandler(void) {
  uint8_t bit_check = (USART2->ISR >> RXNE_BIT_POS) & 0x01UL ? 1 : 0;
  if (ring_buffer == NULL || bit_check == 0) {
    return 0;
  } else {
    uint8_t temp_buffer = USART2->RDR & 0xFFU;
    USART2->ISR &= ~SET_RXNE_FLAG;
    Buffer_Push(ring_buffer, temp_buffer);
  }
  return 1;
}

void UART_Receive_Byte(uint8_t data) {
  USART2->RDR = data;
  USART2->ISR |= SET_RXNE_FLAG;
  if (Is_Interupt_Enable()) {
    UART_IRQHandler();
  }
}
