@echo off
setlocal
cd /d "%~dp0"
where node.exe >nul 2>&1 || (echo Node.js LTS is required. See https://nodejs.org/ & pause & exit /b 1)
if not exist "node_modules\@neteaseapireborn\api\server.js" (
  echo Installing the optional local API and its dependencies using npm...
  call npm.cmd install --prefix "%~dp0." --no-audit --no-fund --ignore-scripts --no-save @neteaseapireborn/api@4.29.7
  if errorlevel 1 (pause & exit /b 1)
)
node.exe "%~dp0service.cjs"
if errorlevel 1 pause
