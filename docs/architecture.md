# Architecture (conception)

## Schéma bloc

```mermaid
flowchart LR
    subgraph PACK["Pack Li-ion 4S 14,8 V / 5 Ah"]
        C1["Cellule 1"] --- C2["Cellule 2"] --- C3["Cellule 3"] --- C4["Cellule 4"]
    end

    subgraph AFE["Chaîne de mesure analogique"]
        DIV["Diviseurs résistifs<br/>4 prises cumulées"]
        SHUNT["Shunt 5 mΩ + ampli bidirectionnel"]
        NTC["NTC 10 kΩ"]
        COMP["Comparateur<br/>court-circuit"]
    end

    subgraph PWR["Étage de puissance"]
        QCHG["MOSFET charge"]
        QDSG["MOSFET décharge"]
        BAL["4 résistances<br/>d'équilibrage passif"]
    end

    subgraph MCU["STM32L475 (firmware C)"]
        ADC["ADC + DMA"]
        SOC["SOC<br/>Coulomb + OCV"]
        FSM["Machine d'états<br/>de protection"]
        BALC["Contrôle équilibrage"]
        TLM["Télémétrie"]
    end

    RADIO["Module LoRa SX1276<br/>868 MHz"]
    GW["Passerelle LoRa"]
    BROKER["MQTT / JSON"]
    TB["ThingsBoard<br/>historique + alertes"]
    LOAD["Charge / chargeur"]

    PACK --> DIV --> ADC
    PACK --> SHUNT --> ADC
    PACK --> NTC --> ADC
    SHUNT --> COMP -->|"IRQ SC"| FSM
    ADC --> SOC
    ADC --> FSM
    ADC --> BALC
    FSM -->|"GPIO"| QCHG
    FSM -->|"GPIO"| QDSG
    BALC -->|"GPIO"| BAL
    BAL --> PACK
    PACK --- QDSG --- QCHG --- LOAD
    SOC --> TLM
    FSM --> TLM
    TLM -->|"SPI"| RADIO
    RADIO -.->|"LoRa 868 MHz"| GW
    GW --> BROKER --> TB
```

## Machine d'états de protection

```mermaid
stateDiagram-v2
    [*] --> INIT
    INIT --> IDLE: auto-test OK (500 ms)
    IDLE --> CHARGING: I > +50 mA
    IDLE --> DISCHARGING: I < -50 mA
    CHARGING --> IDLE: |I| < 50 mA
    DISCHARGING --> IDLE: |I| < 50 mA
    IDLE --> FAULT: défaut
    CHARGING --> FAULT: défaut
    DISCHARGING --> FAULT: défaut
    FAULT --> IDLE: tous défauts effacés
    note right of FAULT
        OV, UV, OC_CHG, OC_DSG, OT, UT, SENSOR :
        effacement automatique (hystérésis)
        SC : latché, acquittement explicite
    end note
```

## Ordonnancement du firmware

```mermaid
flowchart TD
    T["SysTick 1 ms"] --> F10["Flag 10 ms"]
    T --> F1["Flag 1 s"]
    F10 --> M["Mesure ADC"] --> P["Protection + FET"] --> S["SOC"]
    F1 --> B["Équilibrage"] --> J["JSON debug UART"] --> L["Trame LoRa toutes les 30 s"]
    EXTI["IRQ court-circuit"] -->|"coupe les FET immédiatement"| P
```

## Flux de données

```mermaid
sequenceDiagram
    participant N as Nœud BMS (STM32)
    participant G as Passerelle
    participant M as MQTT
    participant T as ThingsBoard
    N->>G: Trame LoRa 18 octets (toutes les 30 s)
    G->>G: Décodage binaire vers JSON
    G->>M: v1/devices/me/telemetry
    M->>T: Télémétrie
    T->>T: Historique + règles d'alerte
```
