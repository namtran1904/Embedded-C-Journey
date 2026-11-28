#ifndef PROTOCOL_PARSER_H
#define PROTOCOL_PARSER_H
#include <stdint.h>

#define START_BYTE 0xAA
#define STOP_BYTE 0x55
#define PROTOCOL_LENGTH 7
#define KEY_LENGTH (PROTOCOL_LENGTH - 2)

typedef enum {
  WAIT_FOR_START = 0,
  WAIT_FOR_TRANSFER,
  WAIT_FOR_END,
} Protocol_State_t;

typedef struct __attribute__((packed)) {
  uint8_t start_byte;
  uint8_t cmd_id_byte;
  uint16_t value_byte;
  uint8_t status_byte;
  uint8_t check_byte;
  uint8_t stop_byte;
} Sensor_Packet_t;

typedef void (*PacketCallBack_t)(const Sensor_Packet_t *data);

typedef struct {
  Protocol_State_t state;
  uint8_t buffer[PROTOCOL_LENGTH];
  uint8_t idx;
  PacketCallBack_t on_packet_cb;
} Parser_t;

void Parser_Init(Parser_t *pParser);

uint8_t Parser_Process_Byte(Parser_t *pParser, uint8_t data,
                            Sensor_Packet_t *pProtocol);

void Packet_Register_CallBack(Parser_t *pParser, PacketCallBack_t cb);

#endif
