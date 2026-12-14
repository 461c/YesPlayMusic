@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "target=YesPlayMusic-Next-x64.exe"
if exist "%target%" goto existing
copy /b parts\00.bin+parts\01.bin+parts\02.bin+parts\03.bin+parts\04.bin+parts\05.bin "%target%.tmp" >nul || goto failed
powershell.exe -NoProfile -NonInteractive -Command "if ((Get-FileHash -LiteralPath './YesPlayMusic-Next-x64.exe.tmp' -Algorithm SHA256 -ErrorAction Stop).Hash -ne 'a52d1565854d1707def718f2a34e6b778b24edb9dfec0897c33b841a5750ec4d') { exit 1 }" || goto failed
ren "%target%.tmp" "%target%" || goto failed
echo Verified. Open %target% to start the player.
goto done
:existing
echo %target% already exists. Move it before assembling another copy.
goto done
:failed
echo Assembly failed. Extract all six parts and try again.
:done
popd
pause
