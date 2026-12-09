/**
 * @file    bms_measure.c
 * @brief   Acquisition ADC (DMA circulaire) : 4 prises de tension, courant, NTC.
 *
 * Ordre des rangs ADC1 (CubeMX) : IN5 (V1), IN6 (V2), IN9 (V3), IN10 (V4),
 * IN11 (courant), IN12 (NTC). Mode scan + continu + DMA circulaire 16 bits.
 */
#include "bms_measure.h"
#include "bms_config.h"
#include <math.h>

#define ADC_NCH   6
#define ADC_OVS   16                      /* cycles moyennés */
#define CH_I      4
#define CH_NTC    5

static ADC_HandleTypeDef *s_hadc;
static uint16_t s_dma[ADC_OVS * ADC_NCH];
static float s_i_zero_mv = BMS_CSA_VREF_MV;

static const float k_ratio[BMS_NUM_CELLS]  = BMS_TAP_RATIO_INIT;
static const float k_gain[BMS_NUM_CELLS]   = BMS_TAP_GAIN_INIT;
static const float k_offset[BMS_NUM_CELLS] = BMS_TAP_OFFSET_MV_INIT;

static float avg_raw(uint8_t ch)
{
    uint32_t s = 0;
    for (uint32_t i = 0; i < ADC_OVS; i++) {
        s += s_dma[i * ADC_NCH + ch];
    }
    return (float)s / (float)ADC_OVS;
}

static float raw_to_mv(float raw)
{
    return raw * BMS_VDDA_MV / BMS_ADC_FULL_SCALE;
}

void bms_measure_start(ADC_HandleTypeDef *hadc)
{
    s_hadc = hadc;
    HAL_ADCEx_Calibration_Start(s_hadc, ADC_SINGLE_ENDED);
    HAL_ADC_Start_DMA(s_hadc, (uint32_t *)s_dma, ADC_OVS * ADC_NCH);
}

void bms_measure_calibrate_current(void)
{
    float acc = 0.0f;
    const int n = 200;
    for (int i = 0; i < n; i++) {
        acc += raw_to_mv(avg_raw(CH_I));
        HAL_Delay(1);
    }
    s_i_zero_mv = acc / (float)n;
}

void bms_measure_process(bms_meas_t *out)
{
    bool ok = true;
    float tap[BMS_NUM_CELLS];

    /* --- Tensions : prises cumulées -> cellules par différence --- */
    for (int k = 0; k < BMS_NUM_CELLS; k++) {
        tap[k] = raw_to_mv(avg_raw((uint8_t)k)) / k_ratio[k] * k_gain[k] + k_offset[k];
    }
    for (int k = 0; k < BMS_NUM_CELLS; k++) {
        float c = (k == 0) ? tap[0] : (tap[k] - tap[k - 1]);
        if (c < 500.0f || c > 5000.0f) {
            ok = false;                       /* fil de prise ouvert / hors plage */
        }
        if (c < 0.0f) c = 0.0f;
        out->cell_mv[k] = (uint16_t)(c + 0.5f);
    }
    out->pack_mv = (uint16_t)(tap[BMS_NUM_CELLS - 1] + 0.5f);

    /* --- Courant : mV ADC -> mV shunt -> A -> mA --- */
    float v_i = raw_to_mv(avg_raw(CH_I));
    float i_ma = (v_i - s_i_zero_mv) / (BMS_CSA_GAIN * BMS_SHUNT_MOHM) * 1000.0f;
    out->current_ma = (int32_t)i_ma;

    /* --- Température : NTC (équation Beta) --- */
    float raw = avg_raw(CH_NTC);
    if (raw < 5.0f || raw > (BMS_ADC_FULL_SCALE - 5.0f)) {
        ok = false;
        out->temp_dc = 250;                   /* valeur neutre */
    } else {
        float r = BMS_NTC_PULLUP_OHM * raw / (BMS_ADC_FULL_SCALE - raw);
        float t_k = 1.0f / (1.0f / BMS_NTC_T0_K + logf(r / BMS_NTC_R0_OHM) / BMS_NTC_BETA);
        out->temp_dc = (int16_t)((t_k - 273.15f) * 10.0f);
    }
    out->sensor_ok = ok;
}
