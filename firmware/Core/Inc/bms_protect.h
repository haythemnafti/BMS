#ifndef BMS_PROTECT_H
#define BMS_PROTECT_H

#include "bms_types.h"

/** Ouvre les deux FET et place la machine d'états en INIT. */
void bms_protect_init(void);

/** À appeler toutes les 10 ms : détection des défauts, machine d'états, FET. */
void bms_protect_step(const bms_meas_t *m, uint32_t dt_ms, bms_data_t *d);

/** À appeler depuis l'IRQ du comparateur de court-circuit (coupe immédiate). */
void bms_protect_sc_isr(void);

/** Acquittement du défaut court-circuit (bouton, commande LoRa descendante...). */
void bms_protect_clear_latched(void);

#endif
