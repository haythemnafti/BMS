/**
 * @file    bms_protect.c
 * @brief   Détection des défauts (avec hystérésis + anti-rebond), machine d'états
 *          INIT / IDLE / CHARGING / DISCHARGING / FAULT et pilotage des FET.
 *
 * Politique :
 *  - OV, OC_CHG, OT, UT, SC, SENSOR  -> FET de charge ouvert
 *  - UV, OC_DSG, OT, SC, SENSOR      -> FET de décharge ouvert
 *  - SC est latché : acquittement explicite (bms_protect_clear_latched)
 *  - OC_CHG / OC_DSG : réarmement automatique après BMS_OC_RETRY_MS
 */
#include "bms_protect.h"
#include "bms_pins.h"
#include <stdlib.h>

static volatile bool s_sc_hw;            /* posé par l'IRQ comparateur   */
static uint8_t  s_faults;
static bms_state_t s_state = BMS_STATE_INIT;
static uint32_t s_init_ms;
static uint32_t s_oc_hold_ms;

/* compteurs d'anti-rebond, un par défaut */
static uint32_t t_ov, t_uv, t_occ, t_ocd, t_sc, t_ot, t_ut, t_sens;

static void fet_write(bool chg, bool dsg)
{
    HAL_GPIO_WritePin(CHG_FET_PORT, CHG_FET_PIN, chg ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(DSG_FET_PORT, DSG_FET_PIN, dsg ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static bool debounce(bool cond, uint32_t *t, uint32_t dt, uint32_t limit)
{
    if (cond) {
        if (*t < limit) *t += dt;
        return *t >= limit;
    }
    *t = 0;
    return false;
}

/* Pose le défaut quand set_cond tient assez longtemps ; l'efface sur clr_cond. */
static void update_fault(uint8_t bit, bool set_cond, bool clr_cond,
                         uint32_t *t, uint32_t dt, uint32_t delay)
{
    if (s_faults & bit) {
        if (clr_cond) { s_faults &= (uint8_t)~bit; *t = 0; }
    } else if (debounce(set_cond, t, dt, delay)) {
        s_faults |= bit;
    }
}

void bms_protect_init(void)
{
    fet_write(false, false);
    s_faults = 0;
    s_state = BMS_STATE_INIT;
    s_init_ms = 0;
    s_sc_hw = false;
}

void bms_protect_sc_isr(void)
{
    /* Coupure immédiate, sans attendre la boucle de 10 ms. */
    CHG_FET_PORT->BSRR = ((uint32_t)CHG_FET_PIN << 16);
    DSG_FET_PORT->BSRR = ((uint32_t)DSG_FET_PIN << 16);
    s_sc_hw = true;
}

void bms_protect_clear_latched(void)
{
    s_sc_hw = false;
    s_faults &= (uint8_t)~FAULT_SC;
    t_sc = 0;
}

void bms_protect_step(const bms_meas_t *m, uint32_t dt, bms_data_t *d)
{
    uint16_t vmax = 0, vmin = 0xFFFF;
    for (int i = 0; i < BMS_NUM_CELLS; i++) {
        if (m->cell_mv[i] > vmax) vmax = m->cell_mv[i];
        if (m->cell_mv[i] < vmin) vmin = m->cell_mv[i];
    }
    const int32_t i_ma = m->current_ma;
    const bool charging = (i_ma > BMS_CURRENT_DEADBAND_MA);

    /* --- Phase d'auto-test au démarrage --- */
    if (s_state == BMS_STATE_INIT) {
        fet_write(false, false);
        s_init_ms += dt;
        if (s_init_ms >= BMS_SELFTEST_MS) {
            s_state = BMS_STATE_IDLE;
        }
        d->state = s_state;
        d->faults = 0;
        d->chg_fet = d->dsg_fet = false;
        return;
    }

    /* --- Détection des défauts --- */
    update_fault(FAULT_OV, vmax >= BMS_OV_MV, vmax <= BMS_OV_REC_MV,
                 &t_ov, dt, BMS_OV_DELAY_MS);
    update_fault(FAULT_UV, vmin <= BMS_UV_MV, vmin >= BMS_UV_REC_MV,
                 &t_uv, dt, BMS_UV_DELAY_MS);

    /* Surcourants : réarmement automatique après temporisation */
    if (s_faults & (FAULT_OC_CHG | FAULT_OC_DSG)) s_oc_hold_ms += dt; else s_oc_hold_ms = 0;
    const bool oc_retry = (s_oc_hold_ms >= BMS_OC_RETRY_MS);
    update_fault(FAULT_OC_CHG, i_ma >= BMS_OC_CHG_MA, oc_retry,
                 &t_occ, dt, BMS_OCC_DELAY_MS);
    update_fault(FAULT_OC_DSG, -i_ma >= BMS_OC_DSG_MA, oc_retry,
                 &t_ocd, dt, BMS_OCD_DELAY_MS);

    /* Court-circuit : matériel (IRQ) ou logiciel, latché */
    update_fault(FAULT_SC, s_sc_hw || (-i_ma >= BMS_SC_MA), false,
                 &t_sc, dt, BMS_SC_DELAY_MS);

    update_fault(FAULT_OT,
                 (m->temp_dc >= BMS_OT_DSG_DC) || (charging && m->temp_dc >= BMS_OT_CHG_DC),
                 m->temp_dc <= BMS_OT_REC_DC, &t_ot, dt, BMS_OT_DELAY_MS);
    update_fault(FAULT_UT, m->temp_dc <= BMS_UT_CHG_DC, m->temp_dc >= BMS_UT_REC_DC,
                 &t_ut, dt, BMS_OT_DELAY_MS);
    update_fault(FAULT_SENSOR, !m->sensor_ok, m->sensor_ok,
                 &t_sens, dt, BMS_SENSOR_DELAY_MS);

    /* --- Autorisation des FET --- */
    const uint8_t chg_block = FAULT_OV | FAULT_OC_CHG | FAULT_SC | FAULT_OT | FAULT_UT | FAULT_SENSOR;
    const uint8_t dsg_block = FAULT_UV | FAULT_OC_DSG | FAULT_SC | FAULT_OT | FAULT_SENSOR;
    const bool chg_en = !(s_faults & chg_block);
    const bool dsg_en = !(s_faults & dsg_block);
    fet_write(chg_en, dsg_en);

    /* --- Machine d'états --- */
    if (s_faults)                        s_state = BMS_STATE_FAULT;
    else if (i_ma >  BMS_CURRENT_DEADBAND_MA) s_state = BMS_STATE_CHARGING;
    else if (i_ma < -BMS_CURRENT_DEADBAND_MA) s_state = BMS_STATE_DISCHARGING;
    else                                 s_state = BMS_STATE_IDLE;

    d->state = s_state;
    d->faults = s_faults;
    d->chg_fet = chg_en;
    d->dsg_fet = dsg_en;
}
