# Système IoT de supervision de batterie (BMS) – STM32 / LoRa

Conception d'un BMS pour un pack **Li-ion 4S (14,8 V, 5 Ah)** : mesure, protections, équilibrage passif,
estimation du SOC et télémétrie LoRa 868 MHz.

> **Statut : conception et firmware C.** L'architecture et le code sont écrits pour un STM32L475VGT6 ;
> ils n'ont pas encore été validés sur une carte réelle. Les valeurs matérielles (shunt, diviseurs,
> courbe OCV, seuils) sont des valeurs de départ à ajuster.

## Description

- **Mesure** : tensions des 4 cellules (diviseurs résistifs + ADC), courant par shunt, température par NTC.
- **Protections** : surtension, sous-tension, surcourant, court-circuit, surchauffe (avec hystérésis et anti-rebond).
- **Équilibrage passif** des cellules.
- **SOC** par comptage de coulombs, recalé par OCV au repos.
- **Machine d'états** : `INIT → IDLE ↔ CHARGING / DISCHARGING → FAULT`.
- **Télémétrie** : trame LoRa binaire de 18 octets (module SX1276, 868 MHz).
- **Supervision visée** : LoRa → passerelle → MQTT/JSON → ThingsBoard (non implémentée dans ce dépôt).

## Schéma bloc

```mermaid
flowchart LR
    PACK["Pack Li-ion 4S<br/>14,8 V / 5 Ah"] --> AFE["Mesure analogique<br/>diviseurs, shunt, NTC"]
    AFE --> MCU["STM32<br/>ADC + DMA<br/>SOC, protections, équilibrage"]
    AFE -->|"comparateur SC"| MCU
    MCU -->|"GPIO"| PWR["MOSFET charge / décharge<br/>+ équilibrage passif"]
    PWR --> PACK
    MCU -->|"SPI"| LORA["LoRa SX1276<br/>868 MHz"]
    LORA -.-> GW["Passerelle"] --> MQTT["MQTT / JSON"] --> TB["ThingsBoard"]
```

Schémas détaillés (architecture, machine d'états, ordonnancement) : [`docs/architecture.md`](docs/architecture.md).

## Arborescence

```
.
├── README.md
├── docs/
│   ├── architecture.md      # schémas blocs, machine d'états
│   └── cubemx_setup.md      # configuration STM32CubeMX
└── firmware/Core/
    ├── Inc/                 # bms_config.h, bms_pins.h, bms_types.h, ...
    └── Src/                 # bms_app.c, bms_measure.c, bms_soc.c, bms_protect.c,
                             # bms_balance.c, bms_telemetry.c, lora_sx1276.c
```

## Utilisation du firmware

1. Créer un projet STM32CubeIDE pour **STM32L475VGT6** (voir [`docs/cubemx_setup.md`](docs/cubemx_setup.md)).
2. Copier `firmware/Core/Inc` et `firmware/Core/Src` dans le projet.
3. Ajouter `BMS_Init()` et `BMS_Process()` dans les blocs `USER CODE` de `main.c`.
4. Ajuster les seuils dans `bms_config.h`, compiler et flasher.

## Protections (seuils par défaut, modifiables)

| Défaut | Seuil | Effet |
|---|---|---|
| Surtension | 4,25 V / cellule | Charge coupée |
| Sous-tension | 2,80 V / cellule | Décharge coupée |
| Surcourant charge / décharge | 5,5 A / 10 A | Coupure, réarmement auto |
| Court-circuit | 16 A ou comparateur | Tout coupé, défaut latché |
| Surchauffe | 60 °C (45 °C en charge) | Tout coupé |
| Sous-température | 0 °C | Charge coupée |

## Trame LoRa (18 octets, little-endian)

| Octet | Champ |
|---|---|
| 0 | ID du nœud |
| 1 | Numéro de séquence |
| 2–9 | 4 × `uint16` tension de cellule (mV) |
| 10–11 | `int16` courant (mA, > 0 = charge) |
| 12–13 | `int16` température (0,1 °C) |
| 14 | SOC (%) |
| 15 | État |
| 16 | Drapeaux de défaut |
| 17 | Masque d'équilibrage |

## À faire

- Validation sur carte : calibration des tensions, mesure du courant, essais des protections.
- Courbe OCV propre aux cellules utilisées.
- Passerelle LoRa → MQTT et tableau de bord ThingsBoard.
- Conception du PCB.

## Licence

MIT, voir [`LICENSE`](LICENSE).
