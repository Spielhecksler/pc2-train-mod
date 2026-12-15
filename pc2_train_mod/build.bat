@echo off
setlocal
set CXX=%~dp0toolchain\llvm\llvm-mingw-20241119-ucrt-i686\bin\i686-w64-mingw32-clang++.exe
if not exist "%CXX%" (
  echo Missing llvm-mingw i686 — see README.txt
  exit /b 1
)
"%CXX%" -O2 -shared -o "%~dp0..\pc2_train_mod.dll" "%~dp0pc2_train_mod.cpp" -lkernel32 -luser32 "-Wl,--kill-at"
echo Built %~dp0..\pc2_train_mod.dll
endlocal
pause   