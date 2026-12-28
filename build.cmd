@echo off
setlocal
cd /d "%~dp0"
if not defined VSCMD_VER (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do call "%%i\VC\Auxiliary\Build\vcvars64.bat" >nul
)
if not exist dist mkdir dist
rc /nologo /fo dist\SegmentCrew.res src\SegmentCrew.rc
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX src\main.cpp dist\SegmentCrew.res /Fodist\main.obj /Fedist\SegmentCrew.exe /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib advapi32.lib comdlg32.lib
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX tests\model.cpp /Fodist\model.obj /Fedist\model-tests.exe /link user32.lib gdi32.lib
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX tests\smoke.cpp /Fodist\smoke.obj /Fedist\smoke-tests.exe /link user32.lib psapi.lib
if errorlevel 1 exit /b 1
dist\model-tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX tests\icon.cpp /Fodist\icon.obj /Fedist\icon-tests.exe /link user32.lib gdi32.lib
if errorlevel 1 exit /b 1
dist\icon-tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX tests\editor.cpp dist\SegmentCrew.res /Fodist\editor.obj /Fedist\editor-tests.exe /link user32.lib gdi32.lib comdlg32.lib
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX tests\displays.cpp /Fodist\displays.obj /Fedist\display-tests.exe /link user32.lib
if errorlevel 1 exit /b 1
dist\display-tests.exe
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /DNOMINMAX tests\windows.cpp /Fodist\windows.obj /Fedist\window-tests.exe /link user32.lib psapi.lib
if errorlevel 1 exit /b 1
copy /y vendor\LICENSE dist\SegmentCrew-LICENSE.txt >nul
copy /y README.md dist\README.md >nul
copy /y LICENSE dist\LICENSE.txt >nul
if not exist dist\Themes mkdir dist\Themes
copy /y themes\*.ini dist\Themes\ >nul
