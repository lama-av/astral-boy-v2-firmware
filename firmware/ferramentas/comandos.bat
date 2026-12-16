@echo off
title Comandos do toy
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0comandos.ps1" %*
pause
