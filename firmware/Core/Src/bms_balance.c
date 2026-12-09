/**
 * @file    bms_balance.c
 * @brief   Équilibrage passif : résistances de décharge PC4..PC7.
 *
 * Cycle de BMS_BAL_PERIOD_S secondes : les résistances sont coupées pendant
 * BMS_BAL_OFF_S pour mesurer des tensions non perturbées, puis le masque est
 * recalculé. Pas de cellules adjacentes simultanées (limite thermique/circuit).
 */
#include "bms_balance.h"
#include "main.h"

static GPIO_TypeDef *const k_port[BMS_NUM_CELLS] = { GPIOC, GPIOC, GPIOC, GPIOC };
static const uint16_t      k_pin[BMS_NUM_CELLS]  = { GPIO_PIN_4, GPIO_PIN_5, GPIO_PIN_6, GPIO_PIN_7 };

static uint8_t  s_mask;
static uint32_t s_sec;

static void apply(uint8_t mask)
{
    for (int i = 0; i < BMS_NUM_CELLS; i++) {
        HAL_GPIO_WritePin(k_port[i], k_pin[i],
                          (mask & (1u << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

void bms_balance_init(void)
{
    s_mask = 0;
    s_sec = 0;
    apply(0);
}

void bms_balance_step(const bms_meas_t *m, bms_state_t st, uint8_t *mask)
{
    s_sec++;

    if (s_sec >= BMS_BAL_PERIOD_S) {
        /* Fin de cycle : tensions mesurées pendant la fenêtre sans bleed. */
        s_sec = 0;
        s_mask = 0;

        uint16_t vmax = 0, vmin = 0xFFFF;
        for (int i = 0; i < BMS_NUM_CELLS; i++) {
            if (m->cell_mv[i] > vmax) vmax = m->cell_mv[i];
            if (m->cell_mv[i] < vmin) vmin = m->cell_mv[i];
        }
        const bool allowed = (st == BMS_STATE_CHARGING || st == BMS_STATE_IDLE) &&
                             m->sensor_ok &&
                             m->temp_dc < BMS_BAL_MAX_TEMP_DC &&
                             vmax >= BMS_BAL_START_MV;
        if (allowed) {
            for (int i = 0; i < BMS_NUM_CELLS; i++) {
                const bool high = (m->cell_mv[i] > vmin + BMS_BAL_DELTA_MV);
                const bool prev = (i > 0) && (s_mask & (1u << (i - 1)));
                if (high && !prev) s_mask |= (uint8_t)(1u << i);
            }
        }
    }

    /* Fenêtre de mesure : tout coupé pendant les BMS_BAL_OFF_S dernières secondes. */
    const bool measuring = (s_sec >= (BMS_BAL_PERIOD_S - BMS_BAL_OFF_S));

    /* Sécurité : coupe immédiate si l'état n'autorise plus l'équilibrage. */
    if (st == BMS_STATE_DISCHARGING || st == BMS_STATE_FAULT || st == BMS_STATE_INIT) {
        s_mask = 0;
    }
    apply(measuring ? 0u : s_mask);
    *mask = measuring ? 0u : s_mask;
}
