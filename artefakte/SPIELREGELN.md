# Spielregeln — PC2 Mod (F8)

## F8 — feste User-Regel

**Ein F8-Druck, aktuelle Filiale, pro Mitarbeiter:**

1. **Gesundheit** starten, wenn `Rating_AdjustB` ≤ 99  
2. **Schnelligkeit** starten, wenn `Rating_AdjustA` ≤ 99  

**Lauf 1–2:** **Health + Speed** parallel, jeweils nur wenn `Rating_*` ≤ 99.  
**Lauf 3+:** Wenn **Health und Speed** fertig (`Rating` > 99) → **nur Serve/Können (Skill)**, wenn `Rating_ClampAdjusted` ≤ 99.  
**Lieferbursch (`prof=3`):** Skill (type 0) per F8 nur wenn `+0x0C` > 99 — im UI der **Einkommen**-Balken (~100 %), nicht Handbuch-„Motivation“; Wert steigt per Vanilla-**Gehalt**-Training (F8 macht kein Gehalt).

Buttons ausblenden = **Vanilla** nach `Window_UpdateStaffPlanPage` (auch wenn F8 `idle`).

Läuft schon Training am MA → **skip** bis Timer leer, dann erneut F8.

Geld nur bei erfolgreichem Start (`GameCanAfford` + `CharacterApplyTraining`).

UI danach: `BranchRefreshStaffUi` + `Window_UpdateStaffPlanPage` (Hauptthread-Sleep).

**F9 im Personal-Tab (seit v2025-12-16f):** Menüpreis-RAM toggeln ok; **kein** Speisekarten-Repaint (`CityBuildingListPage_Update`) — sonst Dienstplan-Grafik kaputt. Personal-Refresh stattdessen.

**F9 bei Speed 2–4 (seit v2025-12-16l):** im **Preisfenster** normale Anzeige-Refresh; im **MA-Tab** nur RAM (Preise im Preisfenster prüfen).

**Speed 1–4 (seit v2025-12-16i):** `Sleep`, `WaitForSingleObject`, `QueryPerformanceCounter`, `timeGetTime` — Faktor 1–4; QPC/TGT **thread-lokal** damit Sim-Uhr überall im Spiel mitläuft (Stadt, Filiale, Warte-Dialoge).

## Sonstiges (Kurz)

- Kellner `+0x824=2`, Lieferbursch-Sonderlogik nur `=3`, nicht F8-Skill.
- Panel-Balken = **Rating**, nicht `+0x28/2C/30` (`MA-panel-kellner.png`).