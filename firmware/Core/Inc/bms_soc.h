#ifndef BMS_SOC_H
#define BMS_SOC_H

#include "bms_types.h"

/** Initialise le SOC à partir de la tension à vide (OCV). */
void  bms_soc_init(const bms_meas_t *m);

/** Comptage de coulombs + recalage OCV au repos / fin de charge. */
void  bms_soc_update(const bms_meas_t *m, uint32_t dt_ms);

/** SOC en % (0..100). */
float bms_soc_get(void);

#endif
