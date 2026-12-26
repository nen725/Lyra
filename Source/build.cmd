@echo off
setlocal
pushd "%~dp0"
if not defined VCToolsInstallDir (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
)
rc /nologo Lyra.rc || exit /b 1
cl /nologo /O1 /utf-8 /std:c++20 /MT /EHsc /DUNICODE /D_UNICODE /W3 Lyra.cpp Lyra.res windowsapp.lib user32.lib gdi32.lib shell32.lib advapi32.lib gdiplus.lib shlwapi.lib winhttp.lib delayimp.lib /link /DELAYLOAD:winhttp.dll /SUBSYSTEM:WINDOWS /OPT:REF /OPT:ICF /OUT:Lyra.exe
if errorlevel 1 exit /b 1
popd
endlocal
