@echo off
setlocal EnableDelayedExpansion
set "ROOT=%~dp0"
set "VER=1.0.3"
set "OUTDIR=%ROOT%..\release\PizzaConn2-MOD_v%VER%"
set "ZIP=%ROOT%..\release\PizzaConn2-MOD_v%VER%.zip"

set "CXX=%ROOT%toolchain\llvm\llvm-mingw-20241119-ucrt-i686\bin\i686-w64-mingw32-clang++.exe"
set "DLL_OUT=%ROOT%dist\staged\pc2_train_mod.dll"
if not exist "%ROOT%dist\staged" mkdir "%ROOT%dist\staged"

if exist "%CXX%" (
  echo === Build DLL ===
  "%CXX%" -O2 -shared -o "%DLL_OUT%" "%ROOT%pc2_train_mod.cpp" -lkernel32 -luser32 "-Wl,--kill-at"
  if errorlevel 1 exit /b 1
  echo === Build inject_pc2.exe ===
  "%CXX%" -O2 -o "%ROOT%inject_pc2.exe" "%ROOT%inject_pc2.cpp" -lkernel32 -static -lpsapi
  if errorlevel 1 exit /b 1
) else (
  echo Hinweis: kein llvm-mingw — nutze vorhandene DLL/Injector
  if not exist "%DLL_OUT%" set "DLL_OUT=%ROOT%dist\pc2_train_mod.dll"
  if not exist "%DLL_OUT%" set "DLL_OUT=%ROOT%..\pc2_train_mod.dll"
  if not exist "%DLL_OUT%" (
    echo FEHLER: weder Toolchain noch pc2_train_mod.dll gefunden
    exit /b 1
  )
  if not exist "%ROOT%inject_pc2.exe" (
    echo FEHLER: inject_pc2.exe fehlt — einmal build_and_inject.bat ausfuehren
    exit /b 1
  )
)

echo === Staging %OUTDIR% ===
if exist "%OUTDIR%" rmdir /s /q "%OUTDIR%"
mkdir "%OUTDIR%"
copy /Y "%DLL_OUT%" "%OUTDIR%\pc2_train_mod.dll" >nul
copy /Y "%ROOT%inject_pc2.exe" "%OUTDIR%\inject_pc2.exe" >nul
copy /Y "%ROOT%..\release\README.txt" "%OUTDIR%\README.txt" >nul
copy /Y "%ROOT%..\release\INSTALL.txt" "%OUTDIR%\INSTALL.txt" >nul
echo PizzaConn2-MOD %VER%> "%OUTDIR%\VERSION.txt"
echo DLL mod_status: v2025-12-16i Sleep+QPC+TGT+WFSO tls-time>> "%OUTDIR%\VERSION.txt"
echo F8-Log: v2025-12-16i>> "%OUTDIR%\VERSION.txt"
echo Build: %DATE% %TIME%>> "%OUTDIR%\VERSION.txt"

if exist "%ZIP%" del /f /q "%ZIP%"
powershell -NoProfile -Command "Compress-Archive -LiteralPath '%OUTDIR%\*' -DestinationPath '%ZIP%' -Force"
if errorlevel 1 (
  echo ZIP fehlgeschlagen — Ordner steht unter %OUTDIR%
  exit /b 1
)

echo.
echo Fertig:
echo   %OUTDIR%
echo   %ZIP%
echo.
echo Zum Veroeffentlichen: siehe D:\PIZZA MOD\VEROEFFENTLICHUNG.md
endlocal
exit /b 0