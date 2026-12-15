# PizzaConn2-MOD v1.0.3

Release — **unified game speed 1–4**, **F8 stability**, **F9 in personnel menu**.

## Download

Use **`PizzaConn2-MOD_v1.0.3.zip`**. Follow **`INSTALL.txt`**.

## Changes (vs v1.0.2)

- **Speed 1–4:** `Sleep`, `WaitForSingleObject`, `QueryPerformanceCounter`, and `timeGetTime` — factor 1×–4× **everywhere** (animations, calendar, waits). QPC/timeGetTime use **per-thread** scaling (TLS) so sim ticks stay correct on multi-threaded builds (GOG/original install).
- **F9:** On the **personnel** sub-tab, no `CityBuildingListPage_Update` (fixes corrupted duty roster UI); RAM price toggle + personnel refresh only.
- **F8/F7:** Branch via **`BranchForGameplay`** (`company+0x148`); `staffCount` guard — **no crash** in MA/menu on clean installs.

After inject, **`mod_status.txt`** should show:

`mod ready v2025-12-16i (Sleep=1 QPC=1 TGT=1 WFSO=1; tls-time; …)`

**F8** log line starts with **`F8 v2025-12-16i`**.

## Features (unchanged)

- Keys **1–4** — simulation speed
- **F9** — branch menu price MAX ↔ MIN; permanent +$20 sell cap
- **F8** — train staff in the **open branch** (vanilla rules)

Save backup before first use. Unofficial fan mod.