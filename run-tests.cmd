@echo off
setlocal
set "CONFIG=%~1"
if not defined CONFIG set "CONFIG=Debug"
if /I not "%CONFIG%"=="Debug" if /I not "%CONFIG%"=="Release" (
  echo Use Debug or Release.
  exit /b 1
)
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo Visual Studio Installer was not found.
  exit /b 1
)
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT (
  echo Visual Studio with C++ tools was not found.
  exit /b 1
)
set "TOOLSET_ARG="
if defined HT_TOOLSET set "TOOLSET_ARG=/p:PlatformToolset=%HT_TOOLSET%"
"%VSROOT%\MSBuild\Current\Bin\MSBuild.exe" "%~dp0HabitTracker.sln" /t:Build /p:Configuration=%CONFIG%;Platform=x64 %TOOLSET_ARG% /m /v:minimal /nologo
if errorlevel 1 exit /b 1
"%~dp0build\%CONFIG%\HabitTracker.DomainTests.exe"
if errorlevel 1 exit /b 1
"%~dp0build\%CONFIG%\HabitTracker.DataTests.exe"
if errorlevel 1 exit /b 1
echo All current checks passed.
exit /b 0

