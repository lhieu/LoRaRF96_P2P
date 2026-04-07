#ifndef SX1278_H
#define SX1278_H

#include "stm32f1xx_hal.h"

void SX1278_RxInit(void);
uint8_t SX1278_Receive(uint8_t *buffer);

uint8_t SX1278_Read(uint8_t addr);
void SX1278_Write(uint8_t addr, uint8_t data);

#endif
