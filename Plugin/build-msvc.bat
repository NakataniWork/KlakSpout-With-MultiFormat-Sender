@echo off
setlocal EnableDelayedExpansion
rem ---------------------------------------------------------------------------
rem Builds the KlakSpout native plugin with MSVC and emits a matching PDB.
rem
rem   build-msvc.bat              -> KlakSpout.dll / .pdb, copied into the UPM
rem                                  package (Packages/jp.keijiro.klak.spout/Plugin)
rem   build-msvc.bat <Name>       -> <Name>.dll / .pdb left in Plugin\build-msvc
rem                                  (for renamed copies such as HoloURPKlakSpout)
rem
rem Requires Visual Studio 2022 or later with the "Desktop development with C++"
rem workload. Run from any prompt; the script locates vcvars64.bat via vswhere,
rem or reuses an already initialised Developer Command Prompt.
rem ---------------------------------------------------------------------------

set "NAME=%~1"
if "%NAME%"=="" set "NAME=KlakSpout"

set "HERE=%~dp0"
set "OUT=%HERE%build-msvc"
set "DEST=%HERE%..\Packages\jp.keijiro.klak.spout\Plugin"

if defined VCINSTALLDIR goto :toolchain_ready

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo error: vswhere.exe not found - install Visual Studio with the C++ workload
    exit /b 1
)
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%i"
if not defined VSROOT (
    echo error: no Visual Studio installation with C++ tools was found
    exit /b 1
)
echo Using %VSROOT%
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 (
    echo error: vcvars64.bat failed
    exit /b 1
)

:toolchain_ready
if not exist "%OUT%" mkdir "%OUT%"
pushd "%OUT%"
del /q *.obj *.dll *.pdb *.exp *.lib 2>nul

echo === compile ===
cl /nologo /c /std:c++20 /O2 /Zi /EHsc /MT /utf-8 /W3 ^
   /DMINI_SPOUTUTILS /DNDEBUG /D_WINDLL ^
   /Fo"%OUT%\\" /Fd"%OUT%\compiler.pdb" ^
   "%HERE%Plugin.cpp" ^
   "%HERE%Spout\SpoutSenderNames.cpp" ^
   "%HERE%Spout\SpoutSharedMemory.cpp" ^
   "%HERE%Spout\SpoutUtils.cpp"
if errorlevel 1 (popd & exit /b 1)

echo === link %NAME%.dll ===
link /nologo /DLL /SUBSYSTEM:WINDOWS /DEBUG:FULL /OPT:REF /OPT:ICF ^
     /PDBALTPATH:%NAME%.pdb ^
     /OUT:"%OUT%\%NAME%.dll" /PDB:"%OUT%\%NAME%.pdb" ^
     Plugin.obj SpoutSenderNames.obj SpoutSharedMemory.obj SpoutUtils.obj ^
     dxgi.lib d3d12.lib d3d11.lib ole32.lib
if errorlevel 1 (popd & exit /b 1)
popd

if /i not "%NAME%"=="KlakSpout" (
    echo === output left in %OUT% ^(not copied to the package^) ===
    dir /b "%OUT%\%NAME%.dll" "%OUT%\%NAME%.pdb"
    exit /b 0
)

echo === copy to package ===
copy /y "%OUT%\KlakSpout.dll" "%DEST%\KlakSpout.dll" >nul || exit /b 1
copy /y "%OUT%\KlakSpout.pdb" "%DEST%\KlakSpout.pdb" >nul || exit /b 1
dir /b "%DEST%\KlakSpout.dll" "%DEST%\KlakSpout.pdb"
echo === done ===
exit /b 0
