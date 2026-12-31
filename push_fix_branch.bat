@echo off
REM Creates a new branch with the overlay-click / driver-message fix and pushes it.
cd /d "%~dp0"

git checkout -B fix/overlay-click-driver-message
git add win_daemon/src/main.c
git commit -m "Fix overlay click handling and clarify optional kernel-driver message"
git push -u origin fix/overlay-click-driver-message

echo.
echo Done. Branch: fix/overlay-click-driver-message
pause