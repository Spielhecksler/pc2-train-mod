# Changelog — PC2 Train Mod

## Release v1.0.4 (2025-12-16)

- Paket: `release/PizzaConn2-MOD_v1.0.4.zip` — DLL **`v2025-12-16l`**: Speed TLS, F8/F9 auf Spielthread, F9 Preisfenster @2–4, F9 MA nur RAM bei Turbo.

## 2025-12-16 (F9 Preisfenster @ Speed 2–4)

- **F9** im **Preisfenster:** `CityBuildingListPage_Update` auch bei Speed **2–4** (sichtbares Toggle).
- **F9** im **MA-Tab:** bei Speed **> 1** weiter nur RAM (kein Personal-Repaint — Crash-Schutz).
- **`v2025-12-16l`**

## 2025-12-16 (F8/F9 @ Speed 4 — kein Crash)

- **F8/F9** nicht mehr im Hotkey-Thread: Queue → **`Sleep`/`WaitForSingleObject`-Hook** (Spielthread).
- Marker **`v2025-12-16j`**; `mod_status`: `F8/F9 main-thread`.

## Release v1.0.3 (2025-12-16)

- Paket: `release/PizzaConn2-MOD_v1.0.3.zip` — DLL **`v2025-12-16i`** (Speed TLS, F9 MA, F8 Branch).

## 2025-12-16 (Speed TLS — alle Spielzeiten)

- **Speed 1–4:** QPC/`timeGetTime` **pro Thread** (TLS), nicht eine globale Fake-Uhr — Sim-Tick-Paare bleiben korrekt.
- Zusätzlich **`WaitForSingleObject`** + alle **`Sleep`**-Wartezeiten skaliert (Factor 1–4).
- Marker **`v2025-12-16i`** (`mod_status`: `Sleep=1 QPC=1 TGT=1 WFSO=1; tls-time`).

## 2025-12-16 (F8-Branch + Speed Sync)

- **F8/F7:** Filiale über `BranchForGameplay` (`company+0x148`), nicht `game+0x9c`-UI-Zweig; `staffCount`-Guard.

## 2025-12-16 (F9 im Personal-Tab)

- **F9** auf MA-/Personal-Tab: Preise nur RAM; **kein** `CityBuildingListPage_Update` (verhindert Grafik-Müll im Dienstplan).
- Stattdessen **Personal-UI-Refresh** über Sleep-Hook; Marker **`v2025-12-16f`**.

## 2025-12-16 (Speed ohne Catch-up-Freeze)

- QPC/`timeGetTime`: **inkrementell** pro Aufruf, **kein Rebase** bei Speed-Wechsel (verhindert 20–60s Sim-Nachholstau / eingefrorene Grafik).
- Cap ~50 ms real pro QPC-Read, 100 ms pro `timeGetTime` — Marker **`v2025-12-16e`**.

## 2025-12-16 (Sim-Speed QPC)

- **Speed 1–4:** zusätzlich IAT-Hooks auf **`QueryPerformanceCounter`** + **`timeGetTime`** (Spieltick nutzt QPC, nicht nur `Sleep`).
- Marker **`v2025-12-16d`**; `mod_status` zeigt `Sleep=1 QPC=1 timeGetTime=1`.

## 2025-12-16 (Sleep-IAT Hint-Fix)

- **Speed-Hook:** Import-Name aus `IMAGE_IMPORT_BY_NAME` (Hint überspringen) — vorher nie `Sleep` gefunden → `sleep hook FAIL`, Tasten 1–4 wirkungslos trotz `speed set to N`.
- Marker **`v2025-12-16c`**; F7/F8 nutzen `BranchForMenuOps` (Menü-WARN ohne Absturz).

## 2025-12-16 (Speed 1–4 Fix)

- Sleep-Hook: **`ms >= 10`** statt `> 10` — Original ruft massenhaft `Sleep(10)` auf, bei `>10` wirkte Speed nie.
- `mod_status.txt`: Zeile **`speed set to N`** bei Taste 1–4; Marker **`v2025-12-16b`**.

## 2025-12-16 (Release 1.0.1 — Hotfix)

- **Injector:** lädt zuerst `pc2_train_mod.dll` neben `inject_pc2.exe` (nicht mehr bevorzugt `pc2_train_mod\dist\` im Spielordner).
- **Sleep-Hook:** optional auch `KERNELBASE.dll`-Import; `mod_status.txt` warnt bei Hook-Fehler (Speed 1–4 aus).
- **F8-Log:** Marker `v2025-12-16`; Hinweis bei Lieferbursch-Skill wenn Einkommen-Balken &lt; 100 %.
- **Release:** ZIP v1.0.1 mit frisch gebauter DLL (v1.0.0-ZIP hatte ältere/kleinere DLL).

## 2025-12-15 (F8 Phase Skill)

- Nach Health+Speed fertig (Rating>99): F8 startet **Skill**; Log `v2025-12-15b`.

## 2025-12-15 (F8 Rating-only skip)

- F8 skip nicht mehr über `+0x28/2C/30` (Screenshot Kellner: Lvl5 bei halbem Health-Balken); nur Rating>99.

## 2025-12-15 (prof 824)

- Lieferbursch-Skill-Gate: **`+0x824==3`**, nicht 2 (Kellner).

## 2025-12-15 (F8 UI + Log)

- Nach F8: `BranchRefreshStaffUi` + `Window_UpdateStaffPlanPage` (Rating-Balken in Liste).
- F8-Log: Level/Rating/Skip pro `staff[n]`.

## 2025-12-15 (F8 Spez User)

- **F8:** 1 Druck = 1 Training/MA; Skip Health/Speed/Skill jeweils bei **Lvl≥5 oder Rating>99**; Reihenfolge Health→Speed→Skill.

## 2025-12-15 (F8 Filiale / UI-Refresh)

- **F8 Gesundheit** skip bei **`healthLvl`≥5** oder Rating>99 (kein 500 € bei vollem Balken); Log erklärt parallele Health-Balken.
- **UI-Refresh** nach F8: `PersonnelPlan_LayoutEmployeeList` + Detail; Training via `CharacterApplyTraining` (`0x4D43A0`) statt nur Timer-RAM.

## 2025-12-15 (F8 UI / Vanilla-Gate)

- **Kein Button-Ausblenden** mehr durch Mod (Angriffe können Stats senken; Vanilla zeigt wieder an).
- **F8** überspringt ein Feld nur bei **Rating > 99** wie der Vanilla-Dialog — nicht nur wegen Level-5-Balken.

## 2025-12-15 (F8 Reihenfolge)

- **F8:** ein Upgrade pro MA und Druck — Health → Speed → Skill; Lieferbursch-Skill gated; Skip bei laufendem Training.

## 2025-12-15 (F9 UI-Sync)

- **F9**: UI-Refresh nutzt `game+0x264` (Speisekarten-Submenu), nicht `0x268`; Slider `0x42c`, Text `0x4f1`/`0x1f43`/`0x51d` + `CompareScreen_UpdateRows` wie Pfeil-Klick.
- **F9 Zurück**: fest **Zutaten 100 %**, **Verkauf +10** (kein Snapshot mehr).
- **F9 Crash/Pfeil**: UI nur noch im **Sleep-Hook** (Hauptthread); Toggle per RAM **beide** 500/20 ↔ 100/10.
- **Load-Crash**: kein Hook/Patch/Speicher in `DllMain` — Init wartet auf gültiges `game`-Objekt (Hintergrund-Thread).
- **Build/Inject**: DLL nach `pc2_train_mod\dist\` (nicht gesperrt wenn Spiel läuft); Re-Inject nur nach **Spiel-Neustart** (`inject_pc2.exe`).

## 2025-12-15 (F9 + Debug)

- **F6/F7**: Menü-/Personal-Debug → `batch_log.txt` (Spielordner)
- **F9**: Toggle Menüpreis aktuelle Filiale — speichern → Verkauf `+0x14ac`=20, Zutaten `+0x14a8`=500 % → F9 zurück
- **Cap Verkaufspreis:** dauerhaft max 20 (`+0x14ac`), periodischer Speicher-Clamp (Slider-Inline-Hook entfernt — Crash)
- Offsets Verkauf/Zutaten per Playtest bestätigt

## 2025-12-15 (Planung)

- `artefakte/`: AUFTRAGSPLANUNG, OFFSET_MATRIX, SPIELREGELN, PIZZA_PREIS_PLAN, dumps/
- Skill `.cursor/skills/pc2-train-mod/`; HANDOFF/AGENTS verlinkt
- Nächster Code-Schritt geplant: BATCHLOG-Erweiterung (noch nicht umgesetzt)

## 2025-12-14 (User)

- F8 nur noch **aktuelle Filiale** (`0x00568728` + `company+0x148`), nicht alle Branches
- Staff: `IdMapLookup` → **Zeiger dereferenzieren** (`*(void**)slot`)
- Upgrade ohne `BuildingValue_ApplyUpgrade` (Timer `= 20` direkt) — UI-Crash vermieden
- Cap Können/Schnelligkeit: value ≥ 119 → Level-Felder `+0x28` / `+0x2C` auf 5
- Gesundheit: Cap per Level-Feld `+0x30` (experimentell; RE vs. Layout offen)
- Speed **1–4**: IAT-Hook auf `Sleep` (`ms > 10`)
- Logging: `batch_log.txt`
- Inject: LLinjector, Vollbild only (kein PC2Fix/dgVoodoo)

## 2025-12-13 (Initial RE + DLL)

- RE aus `openpizza2-main` → `re_notes.md`
- Erste DLL: alle Filialen, `BuildingValue_ApplyUpgrade` + Tutorial-Kosten
- Build: llvm-mingw i686 (`pc2_train_mod\build.bat`)