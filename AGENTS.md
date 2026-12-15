# Pizza Connection 2 — Agent-Onboarding

## Trigger

Wenn der User **„hallo jürgen“** (Groß/Klein egal) schreibt oder ein neuer Chat das PC2-Mod-Projekt fortsetzen soll:

1. **`D:\PIZZA MOD\HANDOFF.txt`** vollständig lesen (aktueller Stand, Offene Punkte, Lektionen)
2. **`CHANGELOG.md`** in diesem Ordner lesen
3. **`artefakte/AUFTRAGSPLANUNG.md`** + **`artefakte/SPIELREGELN.md`** + **`artefakte/OFFSET_MATRIX.md`**; Handbuch: **`artefakte/HANDBUCH_README.md`** → **`handbuch-extract-personal.md`** (PDF: `pizza-connection-2-handbuch.pdf`, nur bei Bedarf)
4. Skill (bei Mod-Arbeit): **`.cursor/skills/pc2-train-mod/SKILL.md`**
5. Bei RE/Offsets zusätzlich: **`re_notes.md`**, bei Bedarf `D:\PIZZA MOD\openpizza2-main\decompiled_fastfood2_named_v2\`

Dann erst fragen oder coden.

## Workspace

| Pfad | Inhalt |
|------|--------|
| `D:\PIZZA MOD\pizza connection 2\` | Spiel + `pc2_train_mod.dll`, Mod-Quellen |
| `D:\PIZZA MOD\HANDOFF.txt` | Handoff (übergeordnet) |
| `D:\PIZZA MOD\openpizza2-main\` | Decompile/Symbole (read-only RE) |

## Arbeitsweise

- Regel **`.cursor/rules/auftragsplan-vor-umsetzung.mdc`:** nach User-Auftrag zuerst **Auftragsplan** in der Antwort, dann Umsetzung.

## Mod kurz

- **32-bit** DLL, **LLinjector** in `fastfood2.exe`
- **F8** Batch-Training aktuelle Filiale; **1–4** Sim-Speed
- Kein Windowed/dgVoodoo-Pfad mehr

## User-Präferenzen (Mod-Edits)

- Lieber **komplette `pc2_train_mod.cpp`** liefern, nicht Fragment-„ersetze Zeile X“
- Nach Änderung: `pc2_train_mod\build.bat` → neu injizieren → `batch_log.txt` prüfen