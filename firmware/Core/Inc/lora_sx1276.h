#ifndef LORA_SX1276_H
#define LORA_SX1276_H

#include <stdint.h>
#include <stdbool.h>
#include "main.h"

/** Initialise le SX1276 (SF7, BW125 kHz, CR4/5, CRC matériel). */
bool lora_init(SPI_HandleTypeDef *hspi, uint32_t freq_hz, int8_t tx_dbm);

/** Lance l'émission (non bloquant). */
bool lora_send_start(const uint8_t *buf, uint8_t len);

/** Retourne true quand l'émission est terminée (puis remet la radio en veille). */
bool lora_tx_done(void);

#endif
