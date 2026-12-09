/**
 * @file    bms_types.h
 * @brief   Types communs du BMS.
 */
#ifndef BMS_TYPES_H
#define BMS_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include "bms_config.h"

typedef enum {
    BMS_STATE_INIT = 0,
    BMS_STATE_IDLE,
    BMS_STATE_CHARGING,
    BMS_STATE_DISCHARGING,
    BMS_STATE_FAULT            /* au moins un défaut actif */
} bms_state_t;

/* Drapeaux de défaut (champ de bits, tient sur 8 bits) */
#define FAULT_OV       (1u << 0)   /* surtension cellule      */
#define FAULT_UV       (1u << 1)   /* sous-tension cellule    */
#define FAULT_OC_CHG   (1u << 2)   /* surcourant charge       */
#define FAULT_OC_DSG   (1u << 3)   /* surcourant décharge     */
#define FAULT_SC       (1u << 4)   /* court-circuit (latché)  */
#define FAULT_OT       (1u << 5)   /* surchauffe              */
#define FAULT_UT       (1u << 6)   /* sous-température charge */
#define FAULT_SENSOR   (1u << 7)   /* capteur hors plage      */

typedef struct {
    uint16_t cell_mv[BMS_NUM_CELLS];
    uint16_t pack_mv;
    int32_t  current_ma;       /* > 0 charge, < 0 décharge */
    int16_t  temp_dc;          /* 0,1 °C                   */
    bool     sensor_ok;
} bms_meas_t;

typedef struct {
    bms_meas_t  meas;
    bms_state_t state;
    uint8_t     faults;
    uint8_t     bal_mask;      /* bit i = cellule i en équilibrage */
    float       soc_pct;
    bool        chg_fet;
    bool        dsg_fet;
} bms_data_t;

#endif /* BMS_TYPES_H */
