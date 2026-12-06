#ifndef DS18B20_H
#define DS18B20_H

#include "stm32h5xx_hal.h"

#define DS18B20_PORT   GPIOB
#define DS18B20_PIN    GPIO_PIN_0      /* PB0 = A3 */

void              DS18B20_Init(void);
HAL_StatusTypeDef DS18B20_StartConversion(void);
HAL_StatusTypeDef DS18B20_ReadTemp(int32_t *milli_c);

#endif
