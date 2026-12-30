@echo off
rem Native Windows NT (Win32) build script for vga-planets-interface (tsgvgapi.DLL)
rem No Python required. Override tool paths via environment variables:
rem   set BC5_DIR=C:\BC5
rem   set WG_INC=C:\WGSDEV\INC
rem   set WG_LIB=C:\WGSDEV\LIB

if "%BC5_DIR%"=="" set BC5_DIR=C:\BC5
if "%WG_INC%"=="" set WG_INC=vendor\inc
if "%WG_LIB%"=="" set WG_LIB=vendor\lib

if not exist obj mkdir obj
if not exist out mkdir out

echo Building NT target tsgvgapi.DLL using %BC5_DIR%\BIN\BCC32.EXE ...
%BC5_DIR%\BIN\BCC32.EXE -c -w -w-pro -w-sig -w-par -3 -a8 -WM -D_RTLDLL -DGCWINNT -d -K -k- -N- -Ob -Oe -Ot -Ol -Oc -Z -Om -Isrc -I%WG_INC% -I%BC5_DIR%\INCLUDE -nobj src\TSGVGAPI.C
if errorlevel 1 goto fail

echo Generating TLINK32 response file obj\link32.rsp ...
echo -Tpd -ap -c -m -V3.10 %BC5_DIR%\LIB\c0d32.obj + > obj\link32.rsp
echo obj\TSGVGAPI.obj + >> obj\link32.rsp
echo , out\tsgvgapi.DLL, out\tsgvgapi.map, %WG_LIB%\wgserver.lib %WG_LIB%\galgsbl.lib %BC5_DIR%\LIB\import32.lib %BC5_DIR%\LIB\cw32mti.lib >> obj\link32.rsp
%BC5_DIR%\BIN\TLINK32.EXE @obj\link32.rsp
if errorlevel 1 goto fail
echo SUCCESS: Built out\tsgvgapi.DLL
goto end

:fail
echo ERROR: NT build of tsgvgapi.DLL failed.
exit /b 1

:end
