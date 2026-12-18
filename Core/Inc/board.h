#pragma once
#include <stdint.h>
void board_init(void);
void timers_start(void);
uint16_t read_pot(void);
void display_range(uint32_t range);

