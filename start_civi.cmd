@echo off
rem Starts the CIVI speech service (port 8001, this laptop only), backend (port 8000, Wi-Fi) and the
rem kiosk web app (port 8080, Wi-Fi; its window shows the link to open on the phone) in three windows.
rem Double-click this file, or run it from a terminal in the repository folder.
cd /d "%~dp0"
if exist "speech_service\.venv\Scripts\python.exe" (
  start "CIVI speech service" cmd /k speech_service\.venv\Scripts\python.exe -m uvicorn civi_speech.main:app --app-dir speech_service --host 127.0.0.1 --port 8001
) else (
  echo Speech service not set up yet: run  py speech_service\setup_speech.py   ^(voice will be unavailable^)
)
start "CIVI backend" cmd /k "cd /d backend && .venv\Scripts\python.exe -m uvicorn main:app --host 0.0.0.0 --port 8000"
if exist "build\web\index.html" (
  start "CIVI web app (phone link)" cmd /k "cd /d backend && .venv\Scripts\python.exe -m app.scripts.serve_web --host 0.0.0.0"
) else (
  echo No web app built yet: run  flutter build web --no-tree-shake-icons --dart-define=CIVI_APP_AUDIO=false --dart-define=CIVI_APP_SPEAKER=true
)
echo Started. Backend: http://127.0.0.1:8000/docs   Speech: http://127.0.0.1:8001/health
echo The phone link is shown in the "CIVI web app (phone link)" window.
