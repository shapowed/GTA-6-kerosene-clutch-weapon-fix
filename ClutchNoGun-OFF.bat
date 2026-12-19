@echo off
rem Turns Clutch No Gun off (renames mods\ClutchNoGun.asi to .off). Close the game first, or reload plugins after.
if exist "%~dp0mods\ClutchNoGun.asi" (ren "%~dp0mods\ClutchNoGun.asi" ClutchNoGun.asi.off && echo Clutch No Gun is OFF. Restart the game.) else (echo Clutch No Gun was already off.)
pause
