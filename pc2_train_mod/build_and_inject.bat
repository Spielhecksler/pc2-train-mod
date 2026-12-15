@echo off
setlocal
set CXX=%~dp0toolchain\llvm\llvm-mingw-20241119-ucrt-i686\bin\i686-w64-mingw32-clang++.exe
if not exist "%CXX%" (
  echo Missing llvm-mingw i686
  exit /b 1
)
if not exist "%~dp0dist\staged" mkdir "%~dp0dist\staged"
set DLL_OUT=%~dp0dist\staged\pc2_train_mod.dll
cd /d "%~dp0.."
"%CXX%" -O2 -shared -o "%DLL_OUT%" "%~dp0pc2_train_mod.cpp" -lkernel32 -luser32 "-Wl,--kill-at"
if errorlevel 1 (
  echo BUILD FAIL - fastfood2 laeuft? dist-Build sollte trotzdem klappen; siehe Fehler oben
  exit /b 1
)
echo Built %DLL_OUT%
REM Root-Kopie nur wenn nicht vom Spiel gelockt
copy /Y "%DLL_OUT%" "%~dp0..\pc2_train_mod.dll" >nul 2>&1
if errorlevel 1 echo Hinweis: pc2_train_mod.dll im Ordner gesperrt - inject nutzt dist\
"%CXX%" -O2 -o "%~dp0inject_pc2.exe" "%~dp0inject_pc2.cpp" -lkernel32 -static -lpsapi
if errorlevel 1 exit /b 1
"%~dp0inject_pc2.exe" "%DLL_OUT%"
set INJERR=%ERRORLEVEL%
endlocal & exit /b %INJERR%