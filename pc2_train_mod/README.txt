pc2_train_mod — F8 batch skill training
======================================

Build:
  pc2_train_mod\build.bat  ->  pc2_train_mod.dll (32-bit)

Load into the game process (pick one):
  1) If your PC2Fix ddraw.dll supports loading plugins, place pc2_train_mod.dll next to
     fastfood2.exe and follow PC2Fix docs.
  2) Use any DLL injector on fastfood2.exe targeting pc2_train_mod.dll.
  3) Rename/copy strategy only if you do NOT already use PC2Fix ddraw proxy.

In-game:
  F8 — one training step per skill line (Können/speed/health), all branches, vanilla
       BuildingValue_ApplyUpgrade + Game_CanAfford. Salary (Gehalt) is never touched.

See re_notes.md for addresses and rules.