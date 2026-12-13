#ifndef BMS_MEASURE_H
#define BMS_MEASURE_H

#include "bms_types.h"
#include "main.h"

/** Calibre l'ADC et lance l'acquisition continue par DMA (6 canaux). */
void bms_measure_start(ADC_HandleTypeDef *hadc);

/** Mesure le zéro du capteur de courant (FET ouverts / pack au repos). */
void bms_measure_calibrate_current(void);

/** Convertit les échantillons DMA en grandeurs physiques. */
void bms_measure_process(bms_meas_t *out);

#endif
