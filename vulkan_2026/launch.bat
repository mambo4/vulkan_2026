@REM set msdev_cmd to your chosen vcvars bat file
set msdev_cmd="%programfiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"

@REM cutomize  %root% to your actual project root (i.e, parent dir of .vscode)
set dir=w:\c
C:\code\vulkan_2026\vulkan_2026\source\main.cpp
set path = %path%;%dir%
Call %msdev_cmd%
cd \d %dir%
code .
pause
