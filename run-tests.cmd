@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo Visual Studio Installer was not found.
  exit /b 1
)
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products Microsoft.VisualStudio.Product.Community -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT (
  echo Visual Studio Community was not found.
  exit /b 1
)
"%VSROOT%\MSBuild\Current\Bin\MSBuild.exe" "%~dp0HabitTracker.sln" /t:Build /p:Configuration=Debug;Platform=x64 /m /v:minimal /nologo
if errorlevel 1 exit /b 1
"%~dp0build\Debug\HabitTracker.DomainTests.exe"
if errorlevel 1 exit /b 1
"%~dp0build\Debug\HabitTracker.DataTests.exe"
if errorlevel 1 exit /b 1
echo All current checks passed.
exit /b 0

