# Auftragsplan — F8 final (abgestimmt 2025-12-15)

**Status:** Referenz für Test & Code-Abgleich. **Keine neue Feature-Wünsche** ohne Update dieses Dokuments.

---

## 1. Verstanden (User-Ziel)

Mit **einem F8** in der **aktuellen Filiale** soll pro Mitarbeiter automatisch das passieren, was im Personal-Panel sichtbar noch offen ist:

1. **Gesundheit (Health)** trainieren, wenn der Health-Balken noch nicht „fertig“ ist.  
2. **Schnelligkeit (Speed)** trainieren, wenn der Speed-Balken noch nicht „fertig“ ist.  

**Phase A:** Health + Speed parallel (jeweils `Rating` ≤ 99).  
**Phase B:** Wenn Health **und** Speed fertig (`Rating` > 99) → **Skill** (Typ 0), wenn Können-Rating ≤ 99.

---

## 2. Was „fertig“ bedeutet (wichtig)

| Quelle | Für F8 nutzen? |
|--------|----------------|
| **Personal-Panel-Balken** (Serve, Speed, Health) | **JA** — entspricht den `Rating_*`-Funktionen |
| `Rating_AdjustB` (Health) | Upgrade wenn **≤ 99** |
| `Rating_AdjustA` (Speed) | Upgrade wenn **≤ 99** |
| `+0x28 / +0x2C / +0x30` im Char-Speicher | **NEIN** — nicht der Balken (Beweis: `MA-panel-kellner.png`, F7 zeigte z. B. `healthLvl=5` bei ~50 % Balken) |
| „Stufe 5“ nur aus Speicherfeld | **NEIN** für Skip-Entscheidung |

Referenz-Screenshot: `artefakte/MA-panel-kellner.png` (Monika Loose, Kellner, alles deutlich unter 100 %).

---

## 3. Soll-Verhalten F8 (Schritt für Schritt)

**Gültig für:** jeden MA in `branch+0x1500` der **aktuellen Filiale** (`0x00568728`).

Pro **staff[n]**:

1. Wenn **irgendein Training** läuft (`+0x825==1` oder Timer `+0x14/+0x18/+0x1c/+0x20` > 0) → **diesen MA überspringen** (kein Geld, kein zweiter Start).  
2. Sonst:  
   - Wenn `Rating_AdjustB` **≤ 99** → **Health** starten (Typ **2**, Kosten über `GameGetCostForType`, Abzug `GameCanAfford`, Start `CharacterApplyTraining`).  
   - Wenn `Rating_AdjustA` **≤ 99** → **Speed** starten (Typ **3**, gleicher Geldweg).  
   - **Typ 0 (Skill/Serve) niemals.**  
3. Health- und Speed-Schritt sind **unabhängig** (beides möglich, auch wenn nur eines Geld hat → das andere kann trotzdem klappen, wenn bezahlbar).

**Nicht:**  
- Kein Durchlaufen bis alle MA alle Stats max.  
- Kein Skill, kein Gehalt (Typ 1).  
- Keine Lieferbursch-Sonder-Skill-Logik an **Kellner (`prof=2`)** — Sonderfall nur **`prof=3`**, und auch dort **kein F8-Skill**.

---

## 4. UI / Vanilla (Erwartung beim Test)

- Während Training: Buttons teils ausgeblendet (Vanilla) — **Mod blendet nichts selbst aus**.  
- Nach F8: UI-Refresh (`BranchRefreshStaffUi` + `Window_UpdateStaffPlanPage` über Sleep-Hook).  
- Blaue/laufende Upgrade-Balken sichtbar, wenn Timer gesetzt (`tmr=20` typisch).

---

## 5. Code-Soll (Abgleich `pc2_train_mod.cpp`)

- Log-Kopf: `=== F8 v2025-12-15: pro MA Health JA + Speed JA ...`  
- Pro MA: `rat H=… Sp=… -> Health:JA/nein Speed:JA/nein`  
- Bis zu zwei Zeilen: `APPLIED type=2` und/oder `APPLIED type=3`, jeweils `tmr=20 ok`  
- **Keine** Zeile `APPLIED type=0`

---

## 6. Testfall Kellner (Monika / ein MA)

**Ausgang (ungefähr, F7):** `rat H=68 Sp=61`, Kellner `prof=2`.

| Schritt | Aktion | Erwartung |
|---------|--------|-----------|
| 1 | Spiel neu starten, DLL injizieren, Personal öffnen | `mod ready` |
| 2 | Optional **F7** | Ratings notieren |
| 3 | Kein laufendes Training | alle `*Tmr=0` |
| 4 | **F8** einmal | Log wie Abschnitt 5 |
| 5 | Im Spiel | Health- **und** Speed-Training sichtbar; **kein** Serve-Training durch F8 |
| 6 | **F8** erneut während Timer laufen | `skip: training aktiv` |

---

## 7. Wenn der Test fehlschlägt

| Symptom | Wahrscheinliche Ursache |
|---------|-------------------------|
| Log ohne `v2025-12-15` | **Alte DLL** — Neustart + Inject |
| Nur `type=0` | Alte DLL oder falscher Build |
| Nur Health, kein Speed | Kein Geld für Speed-Zeile im Log `no money type=3` |
| `skip: training aktiv` | Normal — warten, dann F8 |

---

## 8. Nächste Schritte (nach grünem Test)

- `SPIELREGELN.md` = Kurzfassung (bereits synchron)  
- `HANDOFF.txt` / `CHANGELOG.md` bei Bestätigung durch User  
- Optional später: F8 nur **ausgewählter** MA (`0x0056872C`) — **nicht** Teil dieses Auftrags

---

**Freigabe Umsetzung:** Code entspricht diesem Plan (Stand DLL-Build `F8 v2025-12-15`). User testet mit obiger Checkliste.