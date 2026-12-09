/**
 * @file    bms_soc.c
 * @brief   SOC par comptage de coulombs, recalé par OCV au repos et en fin de charge.
 */
#include "bms_soc.h"
#include <stdlib.h>

/* Courbe OCV (mV/cellule) à 0, 10, ..., 100 % : valeurs typiques NMC,
 * À REMPLACER par la caractérisation des cellules réellement utilisées. */
static const uint16_t k_ocv_mv[11] = {
    3000, 3450, 3580, 3650, 3700, 3750, 3800, 3880, 3970, 4060, 4180
};

static float    s_charge_mah;
static uint32_t s_rest_ms;
static bool     s_ocv_done;

static float ocv_to_soc(uint16_t mv)
{
    if (mv <= k_ocv_mv[0])  return 0.0f;
    if (mv >= k_ocv_mv[10]) return 100.0f;
    for (int i = 0; i < 10; i++) {
        if (mv < k_ocv_mv[i + 1]) {
            float span = (float)(k_ocv_mv[i + 1] - k_ocv_mv[i]);
            return 10.0f * ((float)i + (float)(mv - k_ocv_mv[i]) / span);
        }
    }
    return 100.0f;
}

static uint16_t cell_avg(const bms_meas_t *m)
{
    uint32_t s = 0;
    for (int i = 0; i < BMS_NUM_CELLS; i++) s += m->cell_mv[i];
    return (uint16_t)(s / BMS_NUM_CELLS);
}

void bms_soc_init(const bms_meas_t *m)
{
    s_charge_mah = ocv_to_soc(cell_avg(m)) / 100.0f * BMS_CAPACITY_MAH;
    s_rest_ms = 0;
    s_ocv_done = false;
}

void bms_soc_update(const bms_meas_t *m, uint32_t dt_ms)
{
    /* 1) Comptage de coulombs : mA * ms / 3,6e6 = mAh */
    s_charge_mah += (float)m->current_ma * (float)dt_ms / 3600000.0f;

    /* 2) Recalage OCV après un temps de repos suffisant */
    if (abs(m->current_ma) < BMS_SOC_REST_I_MA) {
        if (s_rest_ms < BMS_SOC_REST_TIME_MS) {
            s_rest_ms += dt_ms;
        } else if (!s_ocv_done) {
            s_charge_mah = ocv_to_soc(cell_avg(m)) / 100.0f * BMS_CAPACITY_MAH;
            s_ocv_done = true;
        }
    } else {
        s_rest_ms = 0;
        s_ocv_done = false;
    }

    /* 3) Recalage fin de charge (100 %) et fin de décharge (0 %) */
    uint16_t vmax = 0, vmin = 0xFFFF;
    for (int i = 0; i < BMS_NUM_CELLS; i++) {
        if (m->cell_mv[i] > vmax) vmax = m->cell_mv[i];
        if (m->cell_mv[i] < vmin) vmin = m->cell_mv[i];
    }
    if (vmax >= BMS_SOC_FULL_CELL_MV && m->current_ma > 0 &&
        m->current_ma < BMS_SOC_TERM_I_MA) {
        s_charge_mah = BMS_CAPACITY_MAH;
    }
    if (vmin <= BMS_SOC_EMPTY_CELL_MV && m->current_ma < 0) {
        s_charge_mah = 0.0f;
    }

    if (s_charge_mah > BMS_CAPACITY_MAH) s_charge_mah = BMS_CAPACITY_MAH;
    if (s_charge_mah < 0.0f)             s_charge_mah = 0.0f;
}

float bms_soc_get(void)
{
    return s_charge_mah / BMS_CAPACITY_MAH * 100.0f;
}
