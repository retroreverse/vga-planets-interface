@echo off
rem Native DOS build script for vga-planets-interface (TSGVGAPI.DLL)
rem No Python required. Override tool paths via environment variables:
rem   set BC_DIR=C:\BC5
rem   set WG_INC=C:\WGSDEV\INC
rem   set WG_LIB=C:\WGSDEV\LIB
rem   set PHAR_DIR=C:\PHARLAP

if "%BC_DIR%"=="" set BC_DIR=C:\BC5
if "%WG_INC%"=="" set WG_INC=C:\WGSDEV\INC
if "%WG_LIB%"=="" set WG_LIB=C:\WGSDEV\LIB
if "%PHAR_DIR%"=="" set PHAR_DIR=C:\PHARLAP

if not exist obj mkdir obj
if not exist out mkdir out

echo Building DOS target TSGVGAPI.DLL using %BC_DIR%\BIN\BCC.EXE ...
%BC_DIR%\BIN\BCC.EXE -c -ml -2 -w- -K -k- -N- -d -ISRC -I%WG_INC% -I%BC_DIR%\INCLUDE -I%PHAR_DIR%\INC -nobj SRC\TSGVGAPI.C
if errorlevel 1 goto fail

%BC_DIR%\BIN\TLINK.EXE /Tw /c /C /m /n obj\TSGVGAPI.obj, out\TSGVGAPI.DLL, out\TSGVGAPI.map, %WG_LIB%\wgserver.lib %WG_LIB%\galgsbl.lib %BC_DIR%\LIB\cl.lib
if errorlevel 1 goto fail
echo SUCCESS: Built out\TSGVGAPI.DLL
goto end

:fail
echo ERROR: DOS build of TSGVGAPI.DLL failed.
exit /b 1

:end
