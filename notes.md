# notes

### Sat 11/30/26
- copied repo from https://github.com/mambo4/c
- modifed launch.bat for this new VSCode .c session

### Tues 12/1/26
- ctrl+shft+p "Terminal: select default profile" to "cmd" (don't know powershell...)
- installed Rad Debugger Communication extension
- updated PATH  see raddbg.exe
- updated launch.json and to run raddbg.exe
- set windows to allow ragddbg to see my main.exe
- ctrl+shft+p  "Chat: Hide AI Features" to turn off AI
- successfully debugged with rad debugger
- added this file
- confgured launch.json for rad debugger
- correctly linked vulkan
    - verified the VULKAN_SDK envvar
    - added "${env:VULKAN_SDK}/Include" to the  "includePath" array in cpp_properties.json
    - added args to "args" in tasks.json
        - "${workspaceFolder}\\source\\main.cpp" 
        - after "/link", add "/LIBPATH:${env:VULKAN_SDK}/Lib",

it still fails, but not on vulkan linker errors.
new bugs is progress.

### Weds 12/2/26
- TBD