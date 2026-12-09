# Configuration STM32CubeMX / CubeIDE (STM32L475VGT6)

## 1. Projet
1. *File → New → STM32 Project*, cible **STM32L475VGT6** (LQFP100).
2. Horloge : HSI/PLL 80 MHz. Debug : SWD.
3. *Project Manager* : cocher « Generate peripheral initialization as a pair of .c/.h files ».

## 2. Périphériques

| Périphérique | Réglage |
|---|---|
| **ADC1** | IN5 (PA0), IN6 (PA1), IN9 (PA4), IN10 (PA5), IN11 (PA6), IN12 (PA7). Résolution 12 bits, *Scan Conversion Mode* ON, *Continuous Conversion* ON, 6 conversions, rangs dans l'ordre IN5, IN6, IN9, IN10, IN11, IN12, temps d'échantillonnage 47,5 cycles ou plus |
| **DMA (ADC1)** | Mode *Circular*, Data Width *Half Word* (périphérique et mémoire), incrément mémoire ON |
| **SPI2** | Master full-duplex, 8 bits, MSB first, CPOL=0 / CPHA=0, prescaler pour ≤ 5 MHz. PB13 SCK, PB14 MISO, PB15 MOSI. NSS = *Disable* (géré par GPIO) |
| **USART2** | 115200 8N1 (PA2/PA3 : brancher un adaptateur USB-UART externe, pas de ST-LINK VCP sur votre carte) |
| **SYS** | Timebase = SysTick (le callback `HAL_SYSTICK_Callback` fournit la base 1 ms) |

## 3. GPIO

| Broche | Fonction | Mode |
|---|---|---|
| PC0 | `CHG_FET` | Sortie push-pull, niveau initial **bas** |
| PC1 | `DSG_FET` | Sortie push-pull, niveau initial **bas** |
| PC4 à PC7 | `BAL1` à `BAL4` | Sorties push-pull, niveau initial bas |
| PB5 | `SC_FAULT` | EXTI front descendant, pull-up, **priorité NVIC la plus haute** |
| PB12 | `LORA_NSS` | Sortie push-pull, niveau initial haut |
| PC8 | `LORA_RST` | Sortie push-pull, niveau initial haut |
| PC9 | `LORA_DIO0` | Entrée (réservé) |
| PA8 | `LED` | Sortie push-pull |

Ces broches sont définies dans `Core/Inc/bms_pins.h` : si vous changez l'affectation, modifiez ce fichier
(et le tableau de `bms_balance.c`).

## 4. Intégration du code
1. Copier `firmware/Core/Inc/*` et `firmware/Core/Src/*` dans le projet (hors `main.c`, `main.h` et fichiers `stm32l4xx_*` générés).
2. Dans `main.c`, uniquement dans les blocs `USER CODE` :
   ```c
   /* USER CODE BEGIN Includes */
   #include "bms_app.h"
   /* USER CODE END Includes */

   /* USER CODE BEGIN 2 */
   BMS_Init();
   /* USER CODE END 2 */

   while (1)
   {
     /* USER CODE BEGIN 3 */
     BMS_Process();
     /* USER CODE END 3 */
   }
   ```
3. *Project → Properties → C/C++ Build → Settings → MCU GCC Linker → Libraries* : ajouter `m` (libm, pour `logf`).
4. Compiler (Ctrl+B) puis flasher.
