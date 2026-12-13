#ifndef BMS_TELEMETRY_H
#define BMS_TELEMETRY_H

#include "bms_types.h"

#define BMS_FRAME_LEN 18u

/**
 * Trame binaire LoRa (little-endian, 18 octets) :
 *  [0]    node id
 *  [1]    numéro de séquence
 *  [2-9]  4 x uint16  tension cellule (mV)
 *  [10-11] int16      courant (mA)
 *  [12-13] int16      température (0,1 °C)
 *  [14]   SOC (%)
 *  [15]   état (bms_state_t)
 *  [16]   drapeaux de défaut
 *  [17]   masque d'équilibrage
 */
uint8_t bms_telemetry_pack(const bms_data_t *d, uint8_t seq, uint8_t *buf);

/** Écrit une ligne JSON de debug dans buf (retourne la longueur). */
int bms_telemetry_json(const bms_data_t *d, char *buf, int size);

#endif
