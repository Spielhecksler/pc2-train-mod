@echo off
title PizzaConn2-MOD - letzter Schritt
echo.
echo  === LETZTER SCHRITT (2 Klicks) ===
echo.
echo  1) Es oeffnet sich der Ordner mit der ZIP-Datei.
echo  2) Es oeffnet sich GitHub im Browser.
echo  3) ZIP in die Browser-Seite ZIEHEN (Attach binaries).
echo  4) Gruen: PUBLISH RELEASE klicken.
echo.
pause
start "" explorer /select,"%CD%\PizzaConn2-MOD_v1.0.0.zip"
start "" "https://github.com/Spielhecksler/pc2-train-mod/releases/new?tag=v1.0.0&title=PizzaConn2-MOD%20v1.0.0"