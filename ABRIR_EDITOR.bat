@echo off
setlocal
cd /d "%~dp0"
set "CMAKE=cmake"
where cmake >nul 2>nul && goto build
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto nocmake
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -find Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`) do set "CMAKE=%%i"
if "%CMAKE%"=="cmake" goto nocmake

:build
echo Preparando o projeto. A primeira vez demora e precisa de internet...
"%CMAKE%" -S . -B build -DEASYRPG_BUILD_EXAMPLES=OFF -DEASYRPG_BUILD_TESTS=OFF
if errorlevel 1 goto fail
"%CMAKE%" --build build --config Release --target EasyRPGEditor --parallel
if errorlevel 1 goto fail
set "EDITOR=build\bin\editor\Release\EasyRPGEditor.exe"
if not exist "%EDITOR%" set "EDITOR=build\bin\editor\EasyRPGEditor.exe"
start "" "%EDITOR%" "%~dp0MeuJogo"
exit /b 0

:nocmake
echo CMake nao encontrado. Instale o Visual Studio com "Desenvolvimento para desktop com C++".
:fail
echo.
echo Algo deu errado. Copie o PRIMEIRO erro acima.
pause
exit /b 1
