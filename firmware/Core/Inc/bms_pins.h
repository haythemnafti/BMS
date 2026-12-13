/**
 * @file    bms_pins.h
 * @brief   Affectation des broches (STM32L475VGT6). À configurer dans STM32CubeMX.
 */
#ifndef BMS_PINS_H
#define BMS_PINS_H

#include "main.h"

/* Commande des MOSFET de puissance (sorties push-pull, niveau haut = passant) */
#define CHG_FET_PORT      GPIOC
#define CHG_FET_PIN       GPIO_PIN_0
#define DSG_FET_PORT      GPIOC
#define DSG_FET_PIN       GPIO_PIN_1

/* Détection matérielle de court-circuit (comparateur, EXTI front descendant) */
#define SC_FAULT_PORT     GPIOB
#define SC_FAULT_PIN      GPIO_PIN_5

/* Équilibrage passif : BAL1..BAL4 = PC4..PC7 (voir bms_balance.c) */

/* LoRa SX1276 sur SPI2 */
#define LORA_NSS_PORT     GPIOB
#define LORA_NSS_PIN      GPIO_PIN_12
#define LORA_RST_PORT     GPIOC
#define LORA_RST_PIN      GPIO_PIN_8
#define LORA_DIO0_PORT    GPIOC
#define LORA_DIO0_PIN     GPIO_PIN_9      /* optionnel (le driver sonde les IRQ) */

/* LED de statut */
#define LED_PORT          GPIOA
#define LED_PIN           GPIO_PIN_8

#endif /* BMS_PINS_H */
