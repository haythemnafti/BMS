#ifndef BMS_BALANCE_H
#define BMS_BALANCE_H

#include "bms_types.h"

void bms_balance_init(void);

/** À appeler toutes les secondes. Met à jour *mask et pilote les résistances. */
void bms_balance_step(const bms_meas_t *m, bms_state_t st, uint8_t *mask);

#endif
