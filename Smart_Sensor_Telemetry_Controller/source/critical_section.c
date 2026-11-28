#include "critical_section.h"
#include <stdint.h>

static uint8_t g_interupt_enabled = 1;
static uint8_t g_nesting_count = 0;

void Enter_Critical(void) {
  if (g_nesting_count == 0) {
    g_interupt_enabled = 0;
  }
  g_nesting_count++;
}

void Exit_Critical(void) {
  if (g_nesting_count > 0) {
    g_nesting_count--;
    if (g_nesting_count == 0) {
      g_interupt_enabled = 1;
    }
  }
}

uint8_t Is_Interupt_Enable(void) { return g_interupt_enabled; }
