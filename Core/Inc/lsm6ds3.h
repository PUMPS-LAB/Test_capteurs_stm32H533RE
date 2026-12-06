#ifndef LSM6DS3_H
#define LSM6DS3_H

#include "stm32h5xx_hal.h"

/* Registres */
#define LSM6DS3_REG_WHO_AM_I    0x0F
#define LSM6DS3_REG_CTRL1_XL    0x10
#define LSM6DS3_REG_CTRL3_C     0x12
#define LSM6DS3_REG_STATUS      0x1E
#define LSM6DS3_REG_OUTX_L_XL   0x28

/* WHO_AM_I */
#define LSM6DS3_ID              0x69   /* LSM6DS3 */
#define LSM6DS3TRC_ID           0x6A   /* LSM6DS3TR-C */

typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint16_t addr;          /* adresse 7 bits decalee a gauche (format HAL) */
    uint8_t  id;            /* valeur lue dans WHO_AM_I */
} LSM6DS3_t;

typedef struct {
    int16_t x, y, z;        /* valeurs brutes */
    int32_t x_mg, y_mg, z_mg;
} LSM6DS3_Accel_t;

HAL_StatusTypeDef LSM6DS3_Init(LSM6DS3_t *dev, I2C_HandleTypeDef *hi2c);
HAL_StatusTypeDef LSM6DS3_DataReady(LSM6DS3_t *dev, uint8_t *ready);
HAL_StatusTypeDef LSM6DS3_ReadAccel(LSM6DS3_t *dev, LSM6DS3_Accel_t *a);

#endif
