# PizzaConn2-MOD v1.0.4

Release — **stable speed 1–4**, **F8/F9 on game thread**, **F9 price UI @ turbo**.

## Download

Use **`PizzaConn2-MOD_v1.0.4.zip`** (not “Source code”). Follow **`INSTALL.txt`**.

## Changes (vs v1.0.3)

- **Speed 1–4:** `Sleep`, `WaitForSingleObject`, `QueryPerformanceCounter`, and `timeGetTime` — factor 1×–4× **everywhere** (animations, calendar, waits). QPC/timeGetTime stay **per-thread** (TLS).
- **F8 / F9:** Hotkeys run on the **game thread** (queued via `Sleep` / `WaitForSingleObject` hooks) — fixes crashes when using F8 or F9 at speed **4**.
- **F9 — price window:** At speed **2–4**, visible MAX ↔ MIN toggle (`CityBuildingListPage_Update`).
- **F9 — personnel tab:** At speed **> 1**, RAM toggle only (no personnel repaint — crash protection). At speed **1**, no wrong menu repaint (duty roster stays clean).
- **F8:** Branch via **`BranchForGameplay`** (`company+0x148`); `staffCount` guard.

After inject, **`mod_status.txt`** should show:

`mod ready v2025-12-16l (Sleep=1 QPC=1 TGT=1 WFSO=1; F9 Preis-UI @2-4) …`

**F8** log line starts with **`F8 v2025-12-16l`**.

## Features (unchanged)

- Keys **1–4** — simulation speed
- **F9** — branch menu price MAX ↔ MIN; permanent +$20 sell cap
- **F8** — train staff in the **open branch** (vanilla rules)
- Optional **F6 / F7** — debug dumps to `batch_log.txt`

Re-inject after every game restart. Save backup before first use. Unofficial fan mod.