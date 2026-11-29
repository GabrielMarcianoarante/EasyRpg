@echo off
setlocal
cd /d "%~dp0"
rem Gera a pasta Jogo_para_jogadores: MeuJogo.exe + scenes + assets. Sem DLLs, sem instalar nada para quem joga.
set "CMAKE=cmake"
where cmake >nul 2>nul && goto build
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto nocmake
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -find Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`) do set "CMAKE=%%i"
if "%CMAKE%"=="cmake" goto nocmake

:build
echo Compilando a versao para jogadores (SFML e runtime do C++ embutidos no .exe)...
"%CMAKE%" -S . -B build_jogo -DEASYRPG_BUILD_EDITOR=OFF -DEASYRPG_BUILD_EXAMPLES=OFF -DEASYRPG_BUILD_TESTS=OFF -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
if errorlevel 1 goto fail
"%CMAKE%" --build build_jogo --config Release --target MeuJogo --parallel
if errorlevel 1 goto fail
set "EXE=build_jogo\bin\editor\Release\MeuJogo.exe"
if not exist "%EXE%" set "EXE=build_jogo\bin\editor\MeuJogo.exe"
if not exist "%EXE%" goto fail
if exist Jogo_para_jogadores rmdir /s /q Jogo_para_jogadores
mkdir Jogo_para_jogadores
copy /y "%EXE%" Jogo_para_jogadores\MeuJogo.exe >nul
xcopy /e /i /y /q MeuJogo\scenes Jogo_para_jogadores\scenes >nul
xcopy /e /i /y /q MeuJogo\assets Jogo_para_jogadores\assets >nul
echo.
echo Pronto! Compacte (zip) a pasta Jogo_para_jogadores e envie. Para jogar: abrir MeuJogo.exe.
pause
exit /b 0

:nocmake
echo CMake nao encontrado. Instale o Visual Studio com "Desenvolvimento para desktop com C++".
:fail
echo.
echo Algo deu errado. Copie o PRIMEIRO erro acima.
pause
exit /b 1
