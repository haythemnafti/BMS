/**
 * @file    bms_app.c
 * @brief   Orchestration : ordonnanceur coopératif (10 ms / 1 s / période télémétrie).
 *
 * Intégration dans le main.c généré par CubeMX :
 *   #include "bms_app.h"                     // USER CODE BEGIN Includes
 *   BMS_Init();                              // USER CODE BEGIN 2
 *   BMS_Process();                           // USER CODE BEGIN 3 (dans while(1))
 */
#include "bms_app.h"
#include "bms_measure.h"
#include "bms_soc.h"
#include "bms_protect.h"
#include "bms_balance.h"
#include "bms_telemetry.h"
#include "lora_sx1276.h"
#include "bms_pins.h"
#include <stdio.h>
#include <string.h>

extern ADC_HandleTypeDef  hadc1;
extern SPI_HandleTypeDef  hspi2;
extern UART_HandleTypeDef huart2;

static bms_data_t g_bms;
static volatile bool f_10ms, f_1s;
static uint16_t c_10ms, c_1s;
static uint32_t s_sec_since_tlm;
static uint8_t  s_seq;
static bool     s_lora_ok, s_tx_busy;

static void debug_print(const char *s)
{
    HAL_UART_Transmit(&huart2, (const uint8_t *)s, (uint16_t)strlen(s), 50);
}

void BMS_Init(void)
{
    memset(&g_bms, 0, sizeof g_bms);

    bms_protect_init();                       /* FET ouverts d'abord */
    bms_balance_init();

    bms_measure_start(&hadc1);
    HAL_Delay(100);                           /* remplissage du buffer DMA */
    bms_measure_calibrate_current();
    bms_measure_process(&g_bms.meas);
    bms_soc_init(&g_bms.meas);
    g_bms.soc_pct = bms_soc_get();

    s_lora_ok = lora_init(&hspi2, BMS_LORA_FREQ_HZ, BMS_LORA_TX_DBM);
    debug_print(s_lora_ok ? "BMS: LoRa OK\r\n" : "BMS: LoRa ABSENT\r\n");
}

void BMS_Tick1ms(void)
{
    if (++c_10ms >= 10)   { c_10ms = 0; f_10ms = true; }
    if (++c_1s   >= 1000) { c_1s = 0;   f_1s = true; }
}

void BMS_Process(void)
{
    if (f_10ms) {
        f_10ms = false;
        bms_measure_process(&g_bms.meas);
        bms_protect_step(&g_bms.meas, 10, &g_bms);
        bms_soc_update(&g_bms.meas, 10);
        g_bms.soc_pct = bms_soc_get();
    }

    if (f_1s) {
        f_1s = false;
        bms_balance_step(&g_bms.meas, g_bms.state, &g_bms.bal_mask);
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);

        char line[160];
        int n = bms_telemetry_json(&g_bms, line, sizeof line);
        if (n > 0) HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)n, 50);

        if (++s_sec_since_tlm >= BMS_TLM_PERIOD_S && s_lora_ok && !s_tx_busy) {
            uint8_t frame[BMS_FRAME_LEN];
            uint8_t len = bms_telemetry_pack(&g_bms, s_seq++, frame);
            s_tx_busy = lora_send_start(frame, len);
            s_sec_since_tlm = 0;
        }
    }

    if (s_tx_busy && lora_tx_done()) {
        s_tx_busy = false;
    }
}

const bms_data_t *BMS_GetData(void)
{
    return &g_bms;
}

/* --------------------------------------------------------- Callbacks HAL -- */
void HAL_SYSTICK_Callback(void)
{
    BMS_Tick1ms();
}

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin == SC_FAULT_PIN) {
        bms_protect_sc_isr();
    }
}
