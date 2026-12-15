# Offset-Matrix — Character / UI

Character-Größe laut RE: **0x828**. Basis = Zeiger aus Staff-Map (`*(void**)slot`).

| Offset | RE-Name (openpizza2) | UI / Mod-Verwendung | Status | Quelle |
|--------|----------------------|---------------------|--------|--------|
| +0x04 | skill | Können-Value, Kosten `(v²)/10` | bestätigt | Handoff, `GameGetCostForType` |
| +0x08 | speed | Schnelligkeit-Value | bestätigt | Handoff |
| +0x0C | motivation | Einkommen-Balken / Lohn? | bestätigt UI | Personnel sliders |
| +0x10 | health | Gesundheit-Rohwert; jung ≈ `Rating_AdjustB` | **bestätigt** | F7 2025-12-15 |
| +0x14 | skill_timer | Training Können | bestätigt | Mod |
| +0x18 | speed_timer | Training Speed | bestätigt | Mod |
| +0x20 | health_timer | Training Health | bestätigt | Mod |
| +0x28 | hair (RE) | Overlay/Chart-Parameter, **≠** Können-Balken-% | **widerlegt** als Lvl | MA-panel-kellner.png |
| +0x2C | eyes (RE) | **≠** Speed-Balken-% | **widerlegt** | Screenshot + F7 Lvl5 bei ~40 % |
| +0x30 | mouth (RE) | **≠** Health-Balken-% | **widerlegt** | Screenshot + F7 Lvl5 bei ~50 % |
| +0x824 | profession | 0 Service, 1 Koch, **2 Kellner**, 3 Lieferbursch | bestätigt | Playtest |
| +0x825 | activity | 1 = Training/Cure | bestätigt | `Game_SetRecordOpenState` |

## Personal-Panel-Balken (Serve / Speed / Health)

| Anzeige | Entspricht | Upgrade-Block Vanilla |
|---------|------------|------------------------|
| Serve (Können) | `Rating_ClampAdjusted` (`0x4D3F90`) | Dialog wenn > 99 |
| Speed | `Rating_AdjustA` (`0x4D3FC0`) | > 99 |
| Health | `Rating_AdjustB` (`0x4D3FE0`) | > 99 |

**F8-Skip:** nur **Rating > 99** pro Typ — nicht `+0x28/2C/30`.

Referenz-Screenshot: `artefakte/MA-panel-kellner.png` (Monika Loose, Health ~halb, F7 trotzdem `healthLvl=5`).

## Globals

| Symbol | Adresse | Status |
|--------|---------|--------|
| g_Game | 0x0057C670 | bestätigt |
| g_Company (UI) | 0x0057C6D0 | bestätigt |
| current branch key | 0x00568728 | bestätigt |
| company branch map | company+0x148 | bestätigt |
| branch staff map | branch+0x1500 | bestätigt |
| branch staff count | branch+0x1514 | bestätigt |

## Testprotokoll

| Datum | Aktion | Notiz |
|-------|--------|-------|
| 2025-12-15 | MA-panel-kellner.png | +0x30=5 bei Health-Balken ~50 % → F8 nutzt nur Rating |