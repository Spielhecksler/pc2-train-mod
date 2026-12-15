# PizzaConn2-MOD v1.0.2

Hotfix release — **simulation speed 1–4** works reliably on a clean GOG install.

## Download

Use **`PizzaConn2-MOD_v1.0.2.zip`**. Follow **`INSTALL.txt`**.

## Fixes (vs v1.0.0 / v1.0.1)

- **Injector** prefers `pc2_train_mod.dll` next to `inject_pc2.exe` (not `pc2_train_mod\dist\`).
- **Speed 1–4:** IAT hooks on `Sleep`, `QueryPerformanceCounter`, and `timeGetTime`; incremental scaling with caps — no multi-second catch-up freeze when switching speed.
- **`mod_status.txt`** should show **`v2025-12-16e`** and **`QPC=1`** after inject.
- **F8** log marker **`v2025-12-16e`**; F7/F8 branch resolve in menu/city UI.

## Features (unchanged)

- Keys **1–4** — simulation speed 1×–4×
- **F9** — branch menu price MAX ↔ MIN; permanent +$20 sell cap
- **F8** — train staff in the **open branch** (vanilla rules)

Save backup before first use. Unofficial fan mod.