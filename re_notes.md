# PC2 Employee Skill Batch Upgrade — RE Notes

Executable: `fastfood2.exe` (SHA256 `18cfd32e…`, Image base `0x00400000` typical for PE).

Symbol source: `openpizza2-main\decompiled_fastfood2_named_v2\full_game_symbols.json` + `full_game_verification\functions\`.

---

## Core training entry point

| Symbol | VA | Role |
|--------|-----|------|
| **`BuildingValue_ApplyUpgrade`** | **`0x004D43A0`** | Internal “start one training step” for personnel (misnamed in RE: operates on `Character` / `0x828` object, not building). |

```cpp
// 0x4d43a0.c — switch(param_1) aka upgrade type
case 0: *(this + 0x14) = 20;  break;  // skill timer → Können
case 1: Person_SetPerformance; Person_SetMotivation(+0x0C); break;  // **Gehalt — mod skips**
case 2: *(this + 0x20) = 20;  break;  // health timer
case 3: *(this + 0x18) = 20;  break;  // speed timer
```

Timers count down in `Rating_DecayAndUpdateIndicators` (`0x004D4170`): each tick while `timer>0`, base stat at `+0x04/+0x08/+0x0C/+0x10` increases by 1.

UI wiring (single step = one button confirm): `PersonnelPlan_WindowProc` `0x004936A0`:

| Gadget | Upgrade type | Max check | Cost type |
|--------|--------------|-----------|-----------|
| `0x480` | `0` skill | `Rating_ClampAdjusted` > 99 | `Game_GetCostForType(.,0)` |
| `0x483` | `3` speed | `Rating_AdjustA` > 99 | `Game_GetCostForType(.,3)` |
| `0x485` | `2` health | `Rating_AdjustB` > 99 | `Game_GetCostForType(.,2)` |
| salary | `1` | `*(emp+0x0C) > 99` income bar | `Game_GetCostForType(.,1)` = 50 |

Confirmed apply after dialog `case -0x18696` (skill): `Game_CanAfford(branch, 0xB, cost, 1, -1)` then `BuildingValue_ApplyUpgrade(emp, 0)`.

---

## Character / employee layout (`0x828` bytes)

From `typed_packets/character_layout.md`:

| Offset | Field | Notes |
|--------|--------|------|
| `+0x004` | `skill` | `Person_SetSkill` |
| `+0x008` | `speed` | |
| `+0x00C` | `motivation` | **Einkommensbalken** in personnel UI (slider `0x457`) |
| `+0x010` | `health` | |
| `+0x014` | `skill_timer` | active skill training if `>0` |
| `+0x018` | `speed_timer` | |
| `+0x01C` | `motivation_timer` | |
| `+0x020` | `health_timer` | |
| `+0x038` | `age` | used in rating clamps |
| `+0x03C` | `performance` | Gehalt display |
| `+0x81C` | `player_slot` | |
| `+0x820` | `branch_id` | |
| `+0x824` | `profession_type` | 0 Service, 1 Koch, **2 Kellner**, **3 Lieferbursch** (Sonder-Skill-UI), … |
| `+0x825` | `activity_state` | `1` = training/cure mode (`Game_SetRecordOpenState` `0x4D4070`) |

**Training skip:** `+0x825 == 1` and/or relevant timer `> 0` (`State_HasFlags` `0x4D42C0`).

**Income cap (Gehalt only in vanilla UI):** `+0x0C > 99` blocks salary (`0x484` path). Mod: skip type `1` only.

---

## Money / ledger

| Symbol | VA |
|--------|-----|
| `Game_GetCostForType` | `0x004D4330` |
| `Game_CanAfford` | `0x00477E40` |

```cpp
// Game_GetCostForType
0 → (skill*skill)/10
1 → 50
2 → 500
3 → (speed*speed)/10
```

`Game_CanAfford(this=branch, ledgerIndex=0xB, amount, deductMoney=1, statsFilter=-1)`:

- Checks player cash at `player+0x108` (double) when `deductMoney != 0`
- Adds to stats ledger slot 11 (`Training/Cure`, see `LEDGER_VERIFICATION.json`)
- Subtracts cash on success

Tutorial discounts (pointer: `game+0x224 + game+0x2f0*4` → `+0xA8`):

| Type | Free if | 15% off if |
|------|---------|------------|
| 0, 3 | `+[0xDC] != 0` | `+[0x1C0] != 0` |
| 2 | `+[0xE0] != 0` | `+[0x1C4] != 0` |

---

## Rating helpers (max = 100 UI points)

| Symbol | VA | Used for type |
|--------|-----|---------------|
| `Rating_ClampAdjusted` | `0x004D3F90` | 0 skill |
| `Rating_AdjustA` | `0x004D3FC0` | 3 speed |
| `Rating_AdjustB` | `0x004D3FE0` | 2 health |

Skip upgrade when rating **> 99** (vanilla checks `99 < rating`).

---

## Iteration: all staff, all branches

| Global | VA | Role |
|--------|-----|------|
| `g_Game` (`DAT_0057C670`) | `0x0057C670` | `int*` to session root |
| Current player slot | `game+0x2EC` | |
| Player companies | `game+0x200` + slot×4 | via `Game_GetPlayerBySlot` `0x488BE0` |

**Company** object:

- Branch map: `company+0x148`, count `company+0x15C` (`Game_CountRecordsWithFlag16F4` pattern)

**Branch** object:

- Staff map: `branch+0x1500`, count `branch+0x1514` (`Game_CountObjectsByType` `0x47AAC0`)
- Lookup: `employee = IDMap_Lookup(branch+0x1500, index, NULL)` → `Character*`

`Game_CanAfford` first argument is **`branch`**, not company.

---

## Related (not used for batch skill mod)

- `SKILL_QUALITY_FUNCTIONS.md` — product quality / `Game_GetSkillRating` (`0x5139E0`), not personnel training.
- `Game_SetRecordOpenState` (`0x4D4070`) — toggles `+0x825` training UI for gangsters (gadget `5000`).
- `Person_SetSkill` (`0x4D4130`) — direct write; mod uses `BuildingValue_ApplyUpgrade` instead per spec.