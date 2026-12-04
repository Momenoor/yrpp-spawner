@echo off
rem Starts the players prepared by Setup-LanTest.ps1 (player 1 = YR-10P, player k = YR-10P-Pk).
rem Usage: Start-LanTest.cmd [number of humans, default 2]
setlocal
set N=%1
if "%N%"=="" set N=2
set BASE=%USERPROFILE%\Games\YR-10P

for /L %%k in (1,1,%N%) do call :start %%k
goto :eof

:start
if "%1"=="1" (set DIR=%BASE%) else (set DIR=%BASE%-P%1)
if not exist "%DIR%\spawn.ini" (
	echo Missing %DIR%\spawn.ini - run Setup-LanTest.ps1 -Humans %N% first
	goto :eof
)
echo Starting P%1 from %DIR%
start "" /D "%DIR%" "%DIR%\Syringe.exe" "gamemd-spawn.exe" "-SPAWN" "-i=Ares.dll" "-i=CnCNet-Spawner.dll" "-i=Phobos.dll" "--args=-SPAWN -LOG -CD"
timeout /t 2 /nobreak >nul
goto :eof
