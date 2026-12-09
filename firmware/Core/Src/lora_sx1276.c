/**
 * @file    lora_sx1276.c
 * @brief   Driver SX1276/RFM95/RA-02 minimal : émission LoRa 868 MHz (SPI, polling).
 */
#include "lora_sx1276.h"
#include "bms_pins.h"

#define REG_FIFO            0x00
#define REG_OP_MODE         0x01
#define REG_FRF_MSB         0x06
#define REG_PA_CONFIG       0x09
#define REG_FIFO_ADDR_PTR   0x0D
#define REG_FIFO_TX_BASE    0x0E
#define REG_IRQ_FLAGS       0x12
#define REG_MODEM_CONFIG1   0x1D
#define REG_MODEM_CONFIG2   0x1E
#define REG_PREAMBLE_MSB    0x20
#define REG_PREAMBLE_LSB    0x21
#define REG_PAYLOAD_LENGTH  0x22
#define REG_MODEM_CONFIG3   0x26
#define REG_SYNC_WORD       0x39
#define REG_VERSION         0x42
#define REG_PA_DAC          0x4D

#define MODE_LONG_RANGE     0x80
#define MODE_SLEEP          0x00
#define MODE_STDBY          0x01
#define MODE_TX             0x03
#define IRQ_TX_DONE         0x08

static SPI_HandleTypeDef *s_spi;

static inline void cs_low(void)  { HAL_GPIO_WritePin(LORA_NSS_PORT, LORA_NSS_PIN, GPIO_PIN_RESET); }
static inline void cs_high(void) { HAL_GPIO_WritePin(LORA_NSS_PORT, LORA_NSS_PIN, GPIO_PIN_SET); }

static void wr(uint8_t reg, uint8_t val)
{
    uint8_t b[2] = { (uint8_t)(reg | 0x80), val };
    cs_low();
    HAL_SPI_Transmit(s_spi, b, 2, 10);
    cs_high();
}

static uint8_t rd(uint8_t reg)
{
    uint8_t a = reg & 0x7F, v = 0;
    cs_low();
    HAL_SPI_Transmit(s_spi, &a, 1, 10);
    HAL_SPI_Receive(s_spi, &v, 1, 10);
    cs_high();
    return v;
}

bool lora_init(SPI_HandleTypeDef *hspi, uint32_t freq_hz, int8_t tx_dbm)
{
    s_spi = hspi;
    cs_high();

    /* Reset matériel */
    HAL_GPIO_WritePin(LORA_RST_PORT, LORA_RST_PIN, GPIO_PIN_RESET);
    HAL_Delay(2);
    HAL_GPIO_WritePin(LORA_RST_PORT, LORA_RST_PIN, GPIO_PIN_SET);
    HAL_Delay(10);

    if (rd(REG_VERSION) != 0x12) {
        return false;                         /* SX1276 absent / SPI en défaut */
    }

    wr(REG_OP_MODE, MODE_SLEEP);              /* bascule LoRa uniquement depuis SLEEP */
    wr(REG_OP_MODE, MODE_LONG_RANGE | MODE_SLEEP);

    uint64_t frf = ((uint64_t)freq_hz << 19) / 32000000ULL;
    wr(REG_FRF_MSB,     (uint8_t)(frf >> 16));
    wr(REG_FRF_MSB + 1, (uint8_t)(frf >> 8));
    wr(REG_FRF_MSB + 2, (uint8_t)(frf));

    if (tx_dbm < 2)  tx_dbm = 2;
    if (tx_dbm > 17) tx_dbm = 17;
    wr(REG_PA_DAC, 0x84);                     /* PA_BOOST normal (≤ 17 dBm) */
    wr(REG_PA_CONFIG, (uint8_t)(0x80 | (tx_dbm - 2)));

    wr(REG_MODEM_CONFIG1, 0x72);              /* BW 125 kHz, CR 4/5, header explicite */
    wr(REG_MODEM_CONFIG2, 0x74);              /* SF7, CRC matériel                    */
    wr(REG_MODEM_CONFIG3, 0x04);              /* AGC automatique                      */
    wr(REG_PREAMBLE_MSB, 0x00);
    wr(REG_PREAMBLE_LSB, 0x08);
    wr(REG_SYNC_WORD, 0x12);                  /* réseau privé (0x34 = LoRaWAN) */
    wr(REG_FIFO_TX_BASE, 0x00);

    wr(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
    return true;
}

bool lora_send_start(const uint8_t *buf, uint8_t len)
{
    if (len == 0) return false;
    wr(REG_OP_MODE, MODE_LONG_RANGE | MODE_STDBY);
    wr(REG_FIFO_ADDR_PTR, 0x00);
    for (uint8_t i = 0; i < len; i++) {
        wr(REG_FIFO, buf[i]);
    }
    wr(REG_PAYLOAD_LENGTH, len);
    wr(REG_IRQ_FLAGS, 0xFF);
    wr(REG_OP_MODE, MODE_LONG_RANGE | MODE_TX);
    return true;
}

bool lora_tx_done(void)
{
    if (rd(REG_IRQ_FLAGS) & IRQ_TX_DONE) {
        wr(REG_IRQ_FLAGS, IRQ_TX_DONE);
        wr(REG_OP_MODE, MODE_LONG_RANGE | MODE_SLEEP);   /* économie d'énergie */
        return true;
    }
    return false;
}
