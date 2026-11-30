@echo off
rem Dragon GFX: shrink screenshots losslessly. Double-click = all PNGs in ..\screenshots,
rem or drag PNG files / folders onto this file. Results go to "small", originals are moved to "original".
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0shrink_png.ps1" %*
pause
