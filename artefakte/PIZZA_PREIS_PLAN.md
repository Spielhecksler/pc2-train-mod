# Forschungsplan — F9 Menüpreis & Zutatenaufschlag

Ziel aus Umsetzungsideen:

- Verkaufspreis-Balken: **max +20** (statt +99).
- **F9:** alle relevanten Pizzen auf Preis **20** und Zutatenpreis **+500 %**.

## Offene Scope-Fragen

1. Gilt F9 nur **aktuelle Filiale** / aktuelles Menü wie F8?
2. „Zutatenpreis +500 %“ — separates Feld im Rezept oder Menü-Tab?
3. Betrifft F9 auch HQ-Standardmenü vs. Filial-Menü?

## RE-Suchliste (openpizza2)

| Stichwort | Symbole / Bereich |
|-----------|-------------------|
| Menü / Preis | `BranchMenu_*`, `Menu_*`, Slider-Gadgets |
| Preis +99 UI | String/Slider Max in UI-Build-Funktionen |
| Speichern | `BranchMenu_Category_Save`, Save-Schema |

## Debug-Strategie (ohne CE)

1. **F6** in der DLL (`batch_log.txt` neben `fastfood2.exe`): Dump von Filiale `+0x14a8` (Preis-%), `+0x14ac` (Offset), `+0x14dc` (Rezept-Company), `+0x177c` (8 Menü-Ratings), optional `game+0x9c` (UI-Filiale).
2. Menü-Editor öffnen, Preis-Slider bewegen, **F6** erneut — Felder vergleichen.
3. **F7**: Personal-Offsets (parallel zu Phase 0).
4. RE-bestätigt (openpizza2): `Branch_ComputeRecipePrice` nutzt `branch+0x14a8` und `+0x14ac`; Rezept-Basis `company+0x44` (`Get_Float44`).
5. Zutaten-Aufschlag (+500 %): noch offen — F6-Rezept-Company-Scan auf Änderung beim Zutaten-Slider.

## Implementierung (später)

- Hotkey **F9** in `pc2_train_mod.cpp`
- Nur nach Eintrag „Offset bestätigt“ in dieser Datei

**Status:** Plan only — nicht coden vor Phase 1 Abschluss (optional parallel RE lesen).