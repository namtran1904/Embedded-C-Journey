#include "critical_section.h"
#include "mock_uart.h"
#include "protocol_parser.h"
#include "q15_math.h"
#include "ring_buffer.h"
#include <stdint.h>
#include <stdio.h>

static void Run_Test_Stage1(void) {
  uint8_t Mock_Ram[16] = {0};

  uint8_t Mock_Data[10] = {0x12, 0xFF, 0xAA, 0x01, 0x40,
                           0x00, 0x00, 0x41, 0x55, 0x34};

  Ring_Buffer_t temp_buffer;
  uint8_t out_byte;
  uint8_t status;

  Ring_Buffer_Init(&temp_buffer, Mock_Ram, 16);

  UART_Init(&temp_buffer);
  // test1
  printf("Test 1.1!\r\n");
  for (uint8_t i = 0; i < 10; i++) {
    UART_Receive_Byte(Mock_Data[i]);
  }

  while (1) {
    Enter_Critical();
    status = Buffer_Pop(&temp_buffer, &out_byte);
    Exit_Critical();
    if (!status) {
      break;
    }
    printf("Da rut ra so: 0x%02X\r\n", out_byte);
  }
  printf("\r\n");

  // test2
  printf("Test 1.2!\r\n");
  Ring_Buffer_Init(&temp_buffer, Mock_Ram, 5);

  UART_Init(&temp_buffer);
  for (uint8_t i = 0; i < 10; i++) {
    UART_Receive_Byte(Mock_Data[i]);
  }
  uint8_t count = 0;
  while (1) {
    Enter_Critical();
    status = Buffer_Pop(&temp_buffer, &out_byte);
    Exit_Critical();
    if (!status) {
      break;
    }
    count++;
    printf("Da rut ra so: 0x%02X\r\n", out_byte);
  }
  printf("So byte da lay ra: %d\r\n", count);
  printf("\r\n");

  // test3
  printf("Test 1.3!\r\n");
  Enter_Critical();
  UART_Receive_Byte(0x77);
  uint8_t interupt_status = Is_Interupt_Enable();
  printf("Kiem tra trang thai ngat: %d\r\n", interupt_status);
  status = Buffer_Pop(&temp_buffer, &out_byte);
  if (!status) {
    printf("Test ket thuc!\n");
    printf("So byte in ra la 0\n");
  }
  Exit_Critical();
  UART_Init(&temp_buffer);
  printf("\r\n");
}

static void Run_Test_Stage2(void) {
  uint8_t Mock_Ram[64] = {0};

  uint8_t out_byte;
  uint8_t status;

  Ring_Buffer_t temp_buffer;
  Ring_Buffer_Init(&temp_buffer, Mock_Ram, 64);
  UART_Init(&temp_buffer);

  Parser_t Parser_Check;
  Sensor_Packet_t Sensor_Pack;
  Parser_Init(&Parser_Check);
  printf("Tong so byte truyen: %zu\r\n", sizeof(Sensor_Pack));

  const uint8_t Mock_Data_1[] = {0x12, 0xFF, 0xAA, 0x01, 0x40,
                                 0x00, 0x00, 0x41, 0x55, 0x34};
  const uint8_t Mock_Data_2[] = {0xAA, 0x02, 0x40, 0x00, 0x01, 0x99, 0x55};
  const uint8_t Mock_Data_3[] = {0xAA, 0x03, 0x40, 0x00, 0x00, 0x42, 0x77};
  const uint8_t Mock_Data_4[] = {0xAA, 0x01, 0x20, 0x00, 0x01, 0x20, 0x55};

  const uint8_t *Packet_List[] = {Mock_Data_1, Mock_Data_2, Mock_Data_3,
                                  Mock_Data_4};

  const uint8_t Packet_Len[] = {sizeof(Mock_Data_1), sizeof(Mock_Data_2),
                                sizeof(Mock_Data_3), sizeof(Mock_Data_4)};

  uint8_t num_in_list = sizeof(Packet_List) / sizeof(Packet_List[0]);

  for (uint8_t i = 0; i < num_in_list; i++) {
    for (uint8_t k = 0; k < Packet_Len[i]; k++) {
      UART_Receive_Byte(Packet_List[i][k]);
    }
  }

  while (1) {
    Enter_Critical();
    status = Buffer_Pop(&temp_buffer, &out_byte);
    Exit_Critical();
    if (!status) {
      break;
    }
    uint8_t check_data =
        Parser_Process_Byte(&Parser_Check, out_byte, &Sensor_Pack);
    if (check_data) {
      printf("cmd_id_byte:0x%02X, value_byte:0x%04X, value_byte:%d, "
             "status_byte: %u\r\n",
             Sensor_Pack.cmd_id_byte, Sensor_Pack.value_byte,
             Sensor_Pack.value_byte, Sensor_Pack.status_byte);
    }
  }
}

static void Data_Process(const Sensor_Packet_t *data) {
  int16_t data_loader = data->value_byte;
  int16_t data_booster = Q15_Mult(data_loader, Float_to_Q15(0.5f));
  float float_data = Q15_to_Float(data_booster);
  if (data->status_byte == 0) {
    printf("[SYSTEM EVENT]: Nhan goi tin hop le!\r\n");
    printf("CMD = 0x%02X\r\n", data->cmd_id_byte);
    printf("Gia tri NDT = %f -> Trang thai: An toan\r\n", float_data);
  } else {
    printf("Trang thai: CANH BAO NUT ONG!\r\n");
    printf("CMD = 0x%02X\r\n", data->cmd_id_byte);
    printf("Gia tri NDT = %f -> Trang thai: Khong An toan\r\n", float_data);
  }
}
static void Run_Test_Stage3(void) {
  uint8_t Mock_Ram[64] = {0};

  uint8_t out_byte;
  uint8_t status;

  Ring_Buffer_t temp_buffer;
  Ring_Buffer_Init(&temp_buffer, Mock_Ram, 64);
  UART_Init(&temp_buffer);

  Parser_t Parser_Check;
  Sensor_Packet_t Sensor_Pack;
  Parser_Init(&Parser_Check);
  Packet_Register_CallBack(&Parser_Check, Data_Process);
  printf("Tong so byte truyen: %zu\r\n", sizeof(Sensor_Pack));

  const uint8_t Mock_Data_1[] = {0x12, 0xFF, 0xAA, 0x01, 0x40,
                                 0x00, 0x00, 0x41, 0x55, 0x34};
  const uint8_t Mock_Data_2[] = {0xAA, 0x02, 0x40, 0x00, 0x01, 0x99, 0x55};
  const uint8_t Mock_Data_3[] = {0xAA, 0x03, 0x40, 0x00, 0x00, 0x42, 0x77};
  const uint8_t Mock_Data_4[] = {0xAA, 0x01, 0x20, 0x00, 0x01, 0x20, 0x55};

  const uint8_t *Packet_List[] = {Mock_Data_1, Mock_Data_2, Mock_Data_3,
                                  Mock_Data_4};

  const uint8_t Packet_Len[] = {sizeof(Mock_Data_1), sizeof(Mock_Data_2),
                                sizeof(Mock_Data_3), sizeof(Mock_Data_4)};

  uint8_t num_in_list = sizeof(Packet_List) / sizeof(Packet_List[0]);

  for (uint8_t i = 0; i < num_in_list; i++) {
    for (uint8_t k = 0; k < Packet_Len[i]; k++) {
      UART_Receive_Byte(Packet_List[i][k]);
    }
  }
  while (1) {
    Enter_Critical();
    status = Buffer_Pop(&temp_buffer, &out_byte);
    Exit_Critical();
    if (!status) {
      break;
    }
    Parser_Process_Byte(&Parser_Check, out_byte, &Sensor_Pack);
  }
}

int main(void) {
  printf("Test so 1!\r\n");
  Run_Test_Stage1();
  printf("\n");
  printf("Test so 2!\r\n");
  Run_Test_Stage2();
  printf("\n");
  printf("Test so 3!\r\n");
  Run_Test_Stage3();
  return 0;
}
