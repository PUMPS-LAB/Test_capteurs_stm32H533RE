#include "ds18b20.h"

#define CMD_SKIP_ROM      0xCC
#define CMD_CONVERT_T     0x44
#define CMD_READ_SCRATCH  0xBE

/* ---- delai en microsecondes avec le compteur de cycles DWT ---- */
static void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    while ((DWT->CYCCNT - start) < ticks) { }
}

static void line_low(void)     { HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_RESET); }
static void line_release(void) { HAL_GPIO_WritePin(DS18B20_PORT, DS18B20_PIN, GPIO_PIN_SET); }
static uint8_t line_read(void) { return HAL_GPIO_ReadPin(DS18B20_PORT, DS18B20_PIN) == GPIO_PIN_SET; }

void DS18B20_Init(void)
{
    GPIO_InitTypeDef g = {0};

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    __HAL_RCC_GPIOB_CLK_ENABLE();
    line_release();
    g.Pin   = DS18B20_PIN;
    g.Mode  = GPIO_MODE_OUTPUT_OD;          /* drain ouvert */
    g.Pull  = GPIO_NOPULL;                  /* pull-up externe 4,7 k */
    g.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(DS18B20_PORT, &g);
}

/* Retourne 1 si le capteur repond (presence pulse) */
static uint8_t ow_reset(void)
{
    line_low();
    delay_us(480);
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    line_release();
    delay_us(70);
    uint8_t present = !line_read();
    __set_PRIMASK(primask);
    delay_us(410);
    return present;
}

static void ow_write_bit(uint8_t bit)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    line_low();
    delay_us(bit ? 6 : 60);
    line_release();
    delay_us(bit ? 64 : 10);
    __set_PRIMASK(primask);
}

static uint8_t ow_read_bit(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    line_low();
    delay_us(3);
    line_release();
    delay_us(9);
    uint8_t bit = line_read();              /* avant 15 us */
    __set_PRIMASK(primask);
    delay_us(55);
    return bit;
}

static void ow_write_byte(uint8_t v)        /* LSB en premier */
{
    for (int i = 0; i < 8; i++) ow_write_bit((v >> i) & 1);
}

static uint8_t ow_read_byte(void)
{
    uint8_t v = 0;
    for (int i = 0; i < 8; i++) v |= (uint8_t)(ow_read_bit() << i);
    return v;
}

static uint8_t crc8(const uint8_t *d, int len)
{
    uint8_t crc = 0;
    while (len--) {
        uint8_t b = *d++;
        for (int i = 0; i < 8; i++) {
            uint8_t mix = (crc ^ b) & 1;
            crc >>= 1;
            if (mix) crc ^= 0x8C;
            b >>= 1;
        }
    }
    return crc;
}

HAL_StatusTypeDef DS18B20_StartConversion(void)
{
    if (!ow_reset()) return HAL_ERROR;
    ow_write_byte(CMD_SKIP_ROM);            /* un seul capteur sur le bus */
    ow_write_byte(CMD_CONVERT_T);
    return HAL_OK;
}

HAL_StatusTypeDef DS18B20_ReadTemp(int32_t *milli_c)
{
    uint8_t s[9];

    if (!ow_reset()) return HAL_ERROR;
    ow_write_byte(CMD_SKIP_ROM);
    ow_write_byte(CMD_READ_SCRATCH);
    for (int i = 0; i < 9; i++) s[i] = ow_read_byte();

    /* s[4] = 0 : ligne bloquee a 0 (le CRC de 9 zeros serait "valide") */
    if (s[4] == 0 || crc8(s, 8) != s[8]) return HAL_ERROR;

    int16_t raw = (int16_t)((s[1] << 8) | s[0]);
    *milli_c = ((int32_t)raw * 1000) / 16;  /* 0,0625 degC par LSB */
    return HAL_OK;
}
