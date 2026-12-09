# Système IoT de supervision de batterie (BMS) – STM32 / LoRa

BMS complet pour un pack **Li-ion 4S (14,8 V, 5 Ah)** : mesure, protections, équilibrage passif,
estimation du SOC et supervision à distance via **LoRa 868 MHz → passerelle → MQTT/JSON → ThingsBoard**.

## Fonctionnalités

- **Mesure** : tensions de 4 cellules (cible ±10 mV après calibration), courant par shunt, température par NTC.
- **Protections** : surtension, sous-tension, surcourant (charge et décharge), court-circuit (comparateur matériel + IRQ), surchauffe, sous-température en charge, capteur hors plage. Hystérésis et anti-rebond sur chaque défaut.
- **Équilibrage passif** avec fenêtre de mesure sans bleed et contraintes thermiques.
- **SOC** par comptage de coulombs, recalé par OCV au repos et en fin de charge/décharge.
- **Machine d'états** : `INIT → IDLE ↔ CHARGING / DISCHARGING → FAULT`.
- **Télémétrie** : trame binaire LoRa de 18 octets, décodée par la passerelle et publiée en JSON.
- **Matériel** : STM32, LoRa 868 MHz et étage de puissance sur un PCB unique (Altium Designer).

## Schéma bloc

```mermaid
flowchart LR
    PACK["Pack Li-ion 4S<br/>14,8 V / 5 Ah"] --> AFE["Mesure analogique<br/>diviseurs, shunt, NTC"]
    AFE --> MCU["STM32<br/>ADC + DMA<br/>SOC, protections, équilibrage"]
    AFE -->|"comparateur SC"| MCU
    MCU -->|"GPIO"| PWR["MOSFET charge / décharge<br/>+ équilibrage passif"]
    PWR --> PACK
    MCU -->|"SPI"| LORA["LoRa SX1276<br/>868 MHz"]
    LORA -.-> GW["Passerelle"] --> MQTT["MQTT / JSON"] --> TB["ThingsBoard<br/>historique + alertes"]
```

Schémas détaillés (architecture, machine d'états, ordonnancement, flux de données) : [`docs/architecture.md`](docs/architecture.md).

## Arborescence

```
.
├── README.md
├── docs/
│   ├── architecture.md        # schémas blocs, machine d'états, séquence
│   └── cubemx_setup.md        # configuration CubeMX pas à pas
├── firmware/Core/
│   ├── Inc/                   # bms_config.h, bms_pins.h, bms_types.h, ...
│   └── Src/                   # bms_app.c, bms_measure.c, bms_soc.c, bms_protect.c,
│                              # bms_balance.c, bms_telemetry.c, lora_sx1276.c
├── gateway/                   # gateway.py : LoRa (série) → MQTT → ThingsBoard
└── hardware/                  # projet Altium (à ajouter)
```

## Démarrage rapide (firmware)

1. Créer un projet STM32CubeIDE pour **STM32L475VGT6** en suivant [`docs/cubemx_setup.md`](docs/cubemx_setup.md).
2. Copier `firmware/Core/Inc` et `firmware/Core/Src` dans le projet.
3. Ajouter les 3 appels `BMS_Init()` / `BMS_Process()` dans les blocs `USER CODE` de `main.c`.
4. Ajuster les seuils dans `bms_config.h`, compiler et flasher.

> Le code cible un STM32L475VGT6 et un SX1276 (RFM95 / RA-02). Pour une autre famille STM32,
> changer l'include HAL dans `main.h` et revoir les canaux ADC et broches dans `bms_pins.h`.

## Protections

| Défaut | Seuil par défaut | Effet | Réarmement |
|---|---|---|---|
| Surtension (OV) | 4,25 V / cellule | Charge coupée | < 4,15 V |
| Sous-tension (UV) | 2,80 V / cellule | Décharge coupée | > 3,00 V |
| Surcourant charge | 5,5 A | Charge coupée | auto après 10 s |
| Surcourant décharge | 10 A | Décharge coupée | auto après 10 s |
| Court-circuit | 16 A ou IRQ comparateur | Tout coupé | **latché**, acquittement explicite |
| Surchauffe | 60 °C (45 °C en charge) | Tout coupé | < 40 °C |
| Sous-température | 0 °C | Charge coupée | > 5 °C |
| Capteur hors plage | fil ouvert, NTC absente | Tout coupé | capteur de nouveau valide |

Tous les seuils sont dans [`bms_config.h`](firmware/Core/Inc/bms_config.h) et sont à valider avec la fiche technique de vos cellules.

## Trame LoRa (18 octets, little-endian)

| Octet | Champ |
|---|---|
| 0 | ID du nœud |
| 1 | Numéro de séquence |
| 2–9 | 4 × `uint16` tension de cellule (mV) |
| 10–11 | `int16` courant (mA, > 0 = charge) |
| 12–13 | `int16` température (0,1 °C) |
| 14 | SOC (%) |
| 15 | État (0 INIT, 1 IDLE, 2 CHARGING, 3 DISCHARGING, 4 FAULT) |
| 16 | Drapeaux de défaut (bit0 OV, 1 UV, 2 OC_CHG, 3 OC_DSG, 4 SC, 5 OT, 6 UT, 7 SENSOR) |
| 17 | Masque d'équilibrage |

Paramètres radio : 868,1 MHz, SF7, BW 125 kHz, CR 4/5, CRC matériel, 14 dBm. Une trame toutes les 30 s
reste très en dessous du duty-cycle de 1 % de la sous-bande EU868.

## Passerelle et ThingsBoard

```bash
pip install -r gateway/requirements.txt
python3 gateway/gateway.py --port /dev/ttyUSB0 --host <serveur-thingsboard> --token <ACCESS_TOKEN>
```

La passerelle attend une ligne `hex[,rssi[,snr]]` par trame reçue (module LoRa récepteur de type ESP32 / Raspberry Pi)
et publie sur `v1/devices/me/telemetry` :

```json
{"ts": 1765290000000, "values": {"cell1_mv": 3700, "cell2_mv": 3702, "cell3_mv": 3698, "cell4_mv": 3701,
 "pack_v": 14.801, "cell_delta_mv": 4, "current_a": -1.25, "temp_c": 27.4, "soc_pct": 62,
 "state": "DISCHARGING", "faults": "NONE", "balancing": 0}}
```

Test du décodage sans matériel : `python3 gateway/gateway.py --hex <trame_hex>`.

Dans ThingsBoard : créer un device, copier son jeton d'accès, puis définir des règles d'alerte sur
`fault_flags != 0`, `soc_pct < 20`, `temp_c > 50`, `cell_delta_mv > 100`, et un tableau de bord avec l'historique des tensions, du courant et de la température.

## Limites connues et pistes d'amélioration

- **Précision ±10 mV** : mesurer des cellules par différence de prises cumulées avec l'ADC interne demande des résistances 0,1 % et une calibration gain/offset par prise (`BMS_TAP_GAIN_INIT`, `BMS_TAP_OFFSET_MV_INIT`). Un AFE dédié (ex. BQ76920/BQ769x0) donne de meilleurs résultats.
- La **courbe OCV** fournie est générique : la remplacer par la caractérisation de vos cellules.
- Le recalage OCV demande 5 minutes de repos ; la relaxation réelle des cellules est plus longue.
- À ajouter : watchdog IWDG, liaison descendante LoRa (acquittement du court-circuit à distance), chauffage/pré-charge à basse température, tests unitaires sur PC.
- Ce firmware est un point de départ : toute utilisation sur un pack réel doit être précédée de tests de sécurité (court-circuit, sur-charge, températures extrêmes) sur banc protégé.

## Licence

MIT, voir [`LICENSE`](LICENSE).
