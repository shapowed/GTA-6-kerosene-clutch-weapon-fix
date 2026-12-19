@echo off
rem Turns Clutch No Gun back on (renames mods\ClutchNoGun.asi.off to .asi).
if exist "%~dp0mods\ClutchNoGun.asi.off" (ren "%~dp0mods\ClutchNoGun.asi.off" ClutchNoGun.asi && echo Clutch No Gun is ON. Restart the game.) else (echo Clutch No Gun was already on, or isn't installed.)
pause
