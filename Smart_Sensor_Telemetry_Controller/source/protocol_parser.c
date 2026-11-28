#include "protocol_parser.h"
#include <stddef.h>
#include <stdint.h>

static uint16_t Combine_Byte(const uint16_t data_in) {
  uint16_t data_out = (data_in << 8) | (data_in >> 8);
  return data_out;
}

static uint8_t Check_Sum(const uint8_t *pdata_in, uint8_t len) {
  uint8_t key = 0;
  for (uint8_t i = 1; i < len; i++) {
    key ^= pdata_in[i];
  }
  return key;
}

void Parser_Init(Parser_t *pParser) {
  if (pParser == NULL) {
    return;
  } else {
    pParser->state = WAIT_FOR_START;
    pParser->idx = 0;
    pParser->on_packet_cb = NULL;
  }
}

void Packet_Register_CallBack(Parser_t *pParser, PacketCallBack_t cb) {
  if (pParser == NULL) {
    return;
  } else {
    pParser->on_packet_cb = cb;
  }
}

static void Packet_Update(Parser_t *pParser, Sensor_Packet_t *pProtocol) {
  if (pParser == NULL) {
    return;
  } else {
    if (pParser->on_packet_cb != NULL) {
      pParser->on_packet_cb(pProtocol);
    }
  }
}

uint8_t Parser_Process_Byte(Parser_t *pParser, uint8_t data,
                            Sensor_Packet_t *pProtocol) {
  if (pParser == NULL || pProtocol == NULL) {
    return 0;
  } else {
    switch (pParser->state) {
    case WAIT_FOR_START:
      if (data != START_BYTE) {
        return 0;
      } else {
        pParser->buffer[pParser->idx] = data;
        pParser->idx += 1;
        pParser->state = WAIT_FOR_TRANSFER;
      }
      break;

    case WAIT_FOR_TRANSFER:
      pParser->buffer[pParser->idx] = data;
      pParser->idx += 1;
      if (pParser->idx >= (PROTOCOL_LENGTH - 1)) {
        pParser->state = WAIT_FOR_END;
      }
      break;

    case WAIT_FOR_END:
      if (data != STOP_BYTE) {
        pParser->idx = 0;
        pParser->state = WAIT_FOR_START;
        return 0;
      } else {
        pParser->buffer[pParser->idx] = data;
        if (Check_Sum(pParser->buffer, KEY_LENGTH) != pParser->buffer[5]) {
          pParser->idx = 0;
          pParser->state = WAIT_FOR_START;
          return 0;
        } else {
          *pProtocol = *(const Sensor_Packet_t *)pParser->buffer;
          pProtocol->value_byte = Combine_Byte(pProtocol->value_byte);
          pParser->idx = 0;
          pParser->state = WAIT_FOR_START;
          Packet_Update(pParser, pProtocol);
          return 1;
        }
      }
    default:
      pParser->idx = 0;
      pParser->state = WAIT_FOR_START;
      return 0;
    }
    return 0;
  }
}
