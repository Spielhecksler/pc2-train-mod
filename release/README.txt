================================================================================
  Pizza Connection 2 — PizzaConn2-MOD  v1.0.3
================================================================================

Kurzbeschreibung
----------------
DLL-Addon für Pizza Connection 2 (Fast Food Tycoon 2): Spielgeschwindigkeit,
Menü-Verkaufspreis begrenzen/umschalten, Personal in der geöffneten Filiale per
Hotkey ausbilden — mit Spielkosten und Vanilla-Trainingslogik.

Download/Updates: https://github.com/Spielhecksler/pc2-train-mod/releases
Installation: siehe INSTALL.txt in diesem Ordner.


Funktionen
----------

1) Spielgeschwindigkeit
   - Tasten 1, 2, 3, 4: Simulationsgeschwindigkeit (1x … 4x).

2) Menüpreis: 20-$-Obergrenze + Max/Min
   - Verkaufspreis-Schieber dauerhaft max. +20 $ (statt +99 $).
   - F9 (aktuelle Filiale): MAX = Zutaten 500 %, Verkauf +20 $
                    MIN = Zutaten 100 %, Verkauf +10 $

3) Personal-Batch (Filiale)
   - F8: filialbezogener Upgrade-Lauf nach Vanilla-Logik (kein Gehalt).
   - Lieferbursch — Können per F8 nur bei Einkommen-Balken ~100 %, wenn H/S
     bereits voll; Gehalt manuell im Spiel.

Optional: F6/F7 schreiben Debug-Infos nach batch_log.txt.


Hotkeys
-------
   1–4     Sim-Geschwindigkeit
   F8      Personal ausbilden (aktuelle Filiale)
   F9      Menüpreis MAX ↔ MIN
   F6/F7   Debug (optional)


Haftung
-------
Inoffizielles Fan-Addon, nicht von Software 2000. Nutzung auf eigene Gefahr.
Getestet mit einer bestimmten fastfood2.exe-Version; andere Builds können
inkompatibel sein. Nur die Mod-Dateien verteilen — nie fastfood2.exe mitliefern.


Technik-Stand: DLL „v2025-12-16i“, F8-Log „v2025-12-16i“ (Dezember 2025).