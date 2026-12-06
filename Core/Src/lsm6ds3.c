#include "lsm6ds3.h"

#define I2C_TIMEOUT_MS  100

static HAL_StatusTypeDef reg_read(LSM6DS3_t *dev, uint8_t reg, uint8_t *buf, uint16_t len)
{
    return HAL_I2C_Mem_Read(dev->hi2c, dev->addr, reg, I2C_MEMADD_SIZE_8BIT,
                            buf, len, I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef reg_write(LSM6DS3_t *dev, uint8_t reg, uint8_t val)
{
    return HAL_I2C_Mem_Write(dev->hi2c, dev->addr, reg, I2C_MEMADD_SIZE_8BIT,
                             &val, 1, I2C_TIMEOUT_MS);
}

HAL_StatusTypeDef LSM6DS3_Init(LSM6DS3_t *dev, I2C_HandleTypeDef *hi2c)
{
    const uint8_t addresses[2] = { 0x6A, 0x6B };   /* SA0 = 0 ou 1 */
    HAL_StatusTypeDef st;

    dev->hi2c = hi2c;
    dev->addr = 0;
    dev->id   = 0;
    HAL_Delay(20);                                  /* temps de boot du capteur */

    /* 1. Trouver le capteur */
    for (int i = 0; i < 2; i++) {
        uint16_t a = (uint16_t)(addresses[i] << 1);
        if (HAL_I2C_IsDeviceReady(hi2c, a, 3, I2C_TIMEOUT_MS) == HAL_OK) {
            dev->addr = a;
            break;
        }
    }
    if (dev->addr == 0) return HAL_ERROR;           /* aucun ACK */

    /* 2. Verifier l'identite */
    st = reg_read(dev, LSM6DS3_REG_WHO_AM_I, &dev->id, 1);
    if (st != HAL_OK) return st;
    if (dev->id != LSM6DS3_ID && dev->id != LSM6DS3TRC_ID) return HAL_ERROR;

    /* 3. Reset logiciel */
    st = reg_write(dev, LSM6DS3_REG_CTRL3_C, 0x01);
    if (st != HAL_OK) return st;
    HAL_Delay(10);

    /* 4. BDU = 1 (bit 6), IF_INC = 1 (bit 2) */
    st = reg_write(dev, LSM6DS3_REG_CTRL3_C, 0x44);
    if (st != HAL_OK) return st;

    /* 5. Accelerometre : ODR = 104 Hz, pleine echelle = +/-2 g */
    return reg_write(dev, LSM6DS3_REG_CTRL1_XL, 0x40);
}

HAL_StatusTypeDef LSM6DS3_DataReady(LSM6DS3_t *dev, uint8_t *ready)
{
    uint8_t s = 0;
    HAL_StatusTypeDef st = reg_read(dev, LSM6DS3_REG_STATUS, &s, 1);
    *ready = (st == HAL_OK) && (s & 0x01);          /* bit XLDA */
    return st;
}

HAL_StatusTypeDef LSM6DS3_ReadAccel(LSM6DS3_t *dev, LSM6DS3_Accel_t *a)
{
    uint8_t b[6];
    HAL_StatusTypeDef st = reg_read(dev, LSM6DS3_REG_OUTX_L_XL, b, 6);
    if (st != HAL_OK) return st;

    /* little-endian, complement a deux */
    a->x = (int16_t)((b[1] << 8) | b[0]);
    a->y = (int16_t)((b[3] << 8) | b[2]);
    a->z = (int16_t)((b[5] << 8) | b[4]);

    /* +/-2 g : 0.061 mg/LSB */
    a->x_mg = ((int32_t)a->x * 61) / 1000;
    a->y_mg = ((int32_t)a->y * 61) / 1000;
    a->z_mg = ((int32_t)a->z * 61) / 1000;
    return HAL_OK;
}
