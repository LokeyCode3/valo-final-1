@echo off
REM Valorant Stealth - Simple Connection Test
REM This script tests the persistent connection between client and daemon

cd /d "%~dp0win_client"

python test_connection.py

pause
