/**
 * @file    bms_config.h
 * @brief   Paramètres du pack Li-ion 4S 14,8 V / 5 Ah et seuils de protection.
 *
 * Tous les seuils sont à valider/ajuster selon la fiche technique des cellules
 * utilisées et selon la calibration réelle de la carte.
 */
#ifndef BMS_CONFIG_H
#define BMS_CONFIG_H

/* ---------------------------------------------------------------- Pack --- */
#define BMS_NUM_CELLS            4
#define BMS_CAPACITY_MAH         5000.0f
#define BMS_NODE_ID              1u          /* identifiant du nœud LoRa */

/* ---------------------------------------------------- Chaîne de mesure --- */
#define BMS_VDDA_MV              3300.0f     /* tension de référence ADC       */
#define BMS_ADC_FULL_SCALE       4095.0f     /* 12 bits                         */

/* Rapport diviseur de chaque prise (V_adc / V_prise). Prises cumulées :
 * prise k = somme des k premières cellules.                                  */
#define BMS_TAP_RATIO_INIT       { 0.7500f, 0.3750f, 0.2500f, 0.1875f }
/* Gain/offset de calibration par prise (à mesurer en production). */
#define BMS_TAP_GAIN_INIT        { 1.0000f, 1.0000f, 1.0000f, 1.0000f }
#define BMS_TAP_OFFSET_MV_INIT   { 0.0f,    0.0f,    0.0f,    0.0f    }

/* Courant : shunt + ampli de mesure bidirectionnel (réf. = VDDA/2). */
#define BMS_SHUNT_MOHM           5.0f        /* shunt 5 mΩ                      */
#define BMS_CSA_GAIN             20.0f       /* ex. INA180A1                    */
#define BMS_CSA_VREF_MV          (BMS_VDDA_MV / 2.0f)
/* Convention : courant > 0 = charge, courant < 0 = décharge. */

/* Température : NTC 10 kΩ / B3950, pull-up 10 kΩ vers VDDA. */
#define BMS_NTC_R0_OHM           10000.0f
#define BMS_NTC_T0_K             298.15f
#define BMS_NTC_BETA             3950.0f
#define BMS_NTC_PULLUP_OHM       10000.0f

/* ------------------------------------------------------- Protections ----- */
/* Tensions de cellule (mV) */
#define BMS_OV_MV                4250u       /* surtension : coupe la charge    */
#define BMS_OV_REC_MV            4150u
#define BMS_UV_MV                2800u       /* sous-tension : coupe la décharge*/
#define BMS_UV_REC_MV            3000u
/* Courants (mA) */
#define BMS_OC_CHG_MA            5500        /* surcourant charge (> 1C)        */
#define BMS_OC_DSG_MA            10000       /* surcourant décharge (2C)        */
#define BMS_SC_MA                16000       /* court-circuit (limite plage CSA)*/
/* Températures (0,1 °C) */
#define BMS_OT_DSG_DC            600         /* surchauffe générale 60 °C       */
#define BMS_OT_CHG_DC            450         /* surchauffe en charge 45 °C      */
#define BMS_OT_REC_DC            400
#define BMS_UT_CHG_DC            0           /* pas de charge sous 0 °C         */
#define BMS_UT_REC_DC            50
/* Temporisations anti-rebond (ms) */
#define BMS_OV_DELAY_MS          1000u
#define BMS_UV_DELAY_MS          1000u
#define BMS_OCC_DELAY_MS         2000u
#define BMS_OCD_DELAY_MS         500u
#define BMS_SC_DELAY_MS          0u          /* immédiat                        */
#define BMS_OT_DELAY_MS          2000u
#define BMS_SENSOR_DELAY_MS      2000u
#define BMS_OC_RETRY_MS          10000u      /* réarmement auto surcourant      */
#define BMS_SELFTEST_MS          500u

/* Détection d'état (mA) */
#define BMS_CURRENT_DEADBAND_MA  50

/* ----------------------------------------------------------- SOC -------- */
#define BMS_SOC_REST_I_MA        100         /* |I| < seuil => repos            */
#define BMS_SOC_REST_TIME_MS     300000UL    /* 5 min de repos => recalage OCV  */
#define BMS_SOC_FULL_CELL_MV     4180u       /* fin de charge                   */
#define BMS_SOC_TERM_I_MA        250         /* courant de fin de charge        */
#define BMS_SOC_EMPTY_CELL_MV    3000u

/* --------------------------------------------------- Équilibrage passif -- */
#define BMS_BAL_START_MV         4100u       /* équilibre au-dessus de ce seuil */
#define BMS_BAL_DELTA_MV         20u         /* écart max toléré                */
#define BMS_BAL_MAX_TEMP_DC      500
#define BMS_BAL_PERIOD_S         10u         /* cycle total                     */
#define BMS_BAL_OFF_S            1u          /* fenêtre de mesure sans bleed    */

/* ------------------------------------------------------- Télémétrie ----- */
#define BMS_TLM_PERIOD_S         30u         /* 1 trame / 30 s (duty-cycle 1 %) */
#define BMS_LORA_FREQ_HZ         868100000UL
#define BMS_LORA_TX_DBM          14

#endif /* BMS_CONFIG_H */
