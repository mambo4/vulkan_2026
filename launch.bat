@REM set msdev_cmd to your chosen vcvars bat file
::set msdev_cmd="%programfiles%\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat"
set msdev_cmd="C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
@REM cutomize  %root% to your actual project root (i.e, parent dir of .vscode)
set dir="C:\code\vulkan_2026"

set path = %path%;%dir%
Call %msdev_cmd%
cd \d %dir%
code .
pause