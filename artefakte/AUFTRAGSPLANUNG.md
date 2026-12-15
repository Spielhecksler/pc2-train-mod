# Auftragsplanung — PC2 Train Mod & Erweiterungen

Stand: 2025-12-15  
Quelle: `D:\PIZZA MOD\fastfood umsetzungsideen.txt`  
**Hinweis:** Spiel-EXE ist **`fastfood2.exe`** (PC2), nicht Fast Food Tycoon 1.

---

## Ziele (Priorität)

| Prio | Thema | Kurz |
|------|--------|------|
| **P0** | Variablen-Zuordnung | Welcher Offset = Health/Speed/Skill/Level/Lohn % — ohne CE |
| **P1** | F8 Upgrade-Reihenfolge | Health → Speed → Skill (Delivery-Sonderregeln) |
| **P2** | F9 Menü-Preis | Cap +20 / Zutaten +500 % |
| **P3** | QoL | Skip bei laufendem Training; Speed auch Numpad 1–4 |

**Explizit nicht:** Lohnerhöhung anfassen, Windowed/dgVoodoo/PC2Fix.

---

## Phase 0 — Projekt-Gedächtnis (einmalig / laufend)

| Artefakt | Pfad | Zweck |
|----------|------|--------|
| Handoff | `D:\PIZZA MOD\HANDOFF.txt` | Session-Übergabe, Adressen, Lektionen |
| Changelog | `pizza connection 2/CHANGELOG.md` | Was wann geändert wurde |
| Onboarding | `AGENTS.md` + „hallo jürgen“ | Neuer Chat |
| **Artefakte** | `pizza connection 2/artefakte/` | Pläne, Offset-Matrix, RE-Notizen |
| **Spielregeln** | `artefakte/SPIELREGELN.md` | Von dir + Debug bestätigte Regeln |
| **Skill** | `.cursor/skills/pc2-train-mod/` | Build, Inject, RE-Pfade, Log-Workflow |
| RE (read-only) | `openpizza2-main/decompiled_fastfood2_named_v2/` | Symbole, Pseudocode |
| Mod-Quelle | `pc2_train_mod/pc2_train_mod.cpp` | Einzige Produktions-DLL-Quelle |
| Inject | `LLInjector_x86.exe` (Pfad vom User) → `pc2_train_mod.dll` | 32-bit |

**Exit Phase 0:** Alle künftigen Tasks aktualisieren mindestens HANDOFF + bei Code-Änderung CHANGELOG + bei neuen Offsets `OFFSET_MATRIX.md`.

---

## Phase 1 — Debug & Offset-Mapping (P0)

**Test-Spielstand:** eine Filiale, **ein** Mitarbeiter, viel Geld (vom User).

### 1.1 BATCHLOG erweitern (nächster Code-Schritt)

Ziel: CE ersetzen durch **strukturierten Dump** pro F8 und optional **F7 = Snapshot einzelner MA**.

Pro Mitarbeiter loggen (Hex + Dezimal):

- Basis `character*`
- `+0x04` skill, `+0x08` speed, `+0x0C` motivation (Einkommen-Balken?), `+0x10` health (RE)
- `+0x14`/`+0x18`/`+0x20` Timer
- `+0x24`–`+0x3C` Kandidaten (Level UI: derzeit `+0x28`, `+0x2C`, `+0x30`)
- `+0x824` profession, `+0x825` activity
- Vor/nach **einem** manuellen Upgrade nur Health / nur Speed / nur Skill

Ausgabe: `batch_log.txt` + optional `artefakte/dumps/YYYYMMDD_HHMMSS.txt`

### 1.2 RE parallel (openpizza2)

- `PersonnelPlan_UpdateEmployeeDetail` — Slider ↔ Offsets
- `PersonnelPlan_WindowProc` — Reihenfolge-Block bei Health vs Skill/Speed
- `BuildingValue_ApplyUpgrade` / Timer-Logik (`0x4D43A0`, `0x4D4170`)
- `character_layout.md` vs. empirische `+0x28` Level-Felder dokumentieren

### 1.3 OFFSET_MATRIX füllen

Siehe `artefakte/OFFSET_MATRIX.md`. Jeder Eintrag: **Status** `vermutet | bestätigt | falsch`.

**Exit Phase 1:** Health-Level/Value eindeutig; Spiel-Block „Skill vor Health“ in Logs nachvollziehbar; Speed/Skill-Level-Felder bestätigt.

---

## Phase 2 — F8 Upgrade-Logik (P1)

**Erst implementieren wenn Phase 1 Health + Level geklärt.**

### Regeln (aus Umsetzungsideen)

1. **Pro Mitarbeiter pro F8-Druck:** zuerst **Health** pushen (sonst blockiert das Spiel später Skill/Speed trotz Kosten).
2. Danach **Speed** schrittweise Richtung Level 5 / 100 %.
3. **Skill** erst mitnehmen wenn Speed Level 5 — außer Health noch nötig, dann Health priorisieren.
4. **Gehalt/Lohn:** nicht anfassen.
5. **Lieferbursch (Delivery):** Skill normal geblockt — F8 soll pushen **dürfen**, aber **erst wenn**:
   - Health Level 5 **oder** 100 %
   - Lohn/Einkommen 100 %
   - Speed Level 5 **oder** 100 %
   - Kosten für Delivery-Skill klären (evtl. 0)

### Technik

- Weiterhin Timer `= 20` + `GameCanAfford` (kein `BuildingValue_ApplyUpgrade`, wenn UI-Crash).
- State-Machine pro MA in einer F8-Runde dokumentieren in `SPIELREGELN.md`.
- Skip: Timer aktiv / `+0x825 == 1` / manuelles Training läuft.

**Exit Phase 2:** Ein-Klick-F8 erfüllt Reihenfolge auf Testsave + Delivery-MA ohne Softlock.

---

## Phase 3 — F9 Pizza-Menüpreis (P2)

**Vor Implementierung:** `artefakte/PIZZA_PREIS_PLAN.md` abarbeiten.

- Problem: Preisbalken bis +99 → Cap **max +20** (Menü, nicht Zutatenleiste).
- **F9:** alle Pizzen (Scope klären: aktuelle Filiale / globales Menü?) auf Preis **20** und Zutatenpreis **+500 %**.

Schritte:

1. RE: Menü-Editor UI (`BranchMenu_*`, Slider-Gadgets) in openpizza2 suchen.
2. Debug-Plan (Pointer-Kette oder Batch-Dump beim Slider bewegen).
3. DLL-Hotkey F9 erst nach bestätigtem Offset.

**Exit Phase 3:** F9 setzt Preise im Testfall messbar korrekt.

---

## Phase 4 — QoL (P3)

- Speed **VK_NUMPAD1–4** zusätzlich zu `0x31–0x34`
- Debug-`[DBG]`-Blöcke aus Release-Build entfernen (oder `#ifdef MOD_DEBUG`)
- ZIP: `pc2_train_mod.dll` + README für Teilen

---

## Abhängigkeiten (Grafik)

```text
Phase 0 (Gedächtnis)
    → Phase 1 (Offsets + BATCHLOG)
        → Phase 2 (F8 Logik)
        → Phase 3 (F9 Pizza)   [parallel möglich nach RE-Start]
    → Phase 4 (QoL, jederzeit kleine PRs)
```

---

## Nächster konkreter Schritt (empfohlen)

1. User bestätigt Test-Spielstand-Pfad (`save_*.piz`).
2. **Implementierung Phase 1.1** — erweiterter BATCHLOG + Dump-Vorlage (ein PR).
3. Ein manueller Health-Upgrade-Zyklus → Dump in `OFFSET_MATRIX.md` eintragen.

**Bis dahin:** keine Änderung an F8-Reihenfolge oder F9 (nur Planung/Artefakte).