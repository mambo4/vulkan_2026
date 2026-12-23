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
- resolving compiler errors 
- ref to last years Vulkan code study to resolve some errors
- example code is using c++20 style struct initialization:
```
    VkApplicationInfo appInfo = {0
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "Vulkan C Debug",
        .applicationVersion = VK_MAKE_VERSION,
        .apiVersion = VK_API_VERSION_1_3
    };

```
- but MSVC / cl.exe uses c++ 14 bny default so I have to :
```
    VkInstanceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pNext = &debugCreateInfo;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enableLayer = 1;
    createInfo.ppEnabledLayerNames = validationLayers;
    createInfo.enabledExtensionCount = 1;
    createInfo.ppEnabledExtensions = extensions;
```
- linker errros are the thing that most sucks about C /C++
- to fix `error LNK2019: unresolved external symbol` for missing c libs, this was added to c_cpp_properties.json "includePath" AND `tasks.json` "args":
```
               "C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/VC/Tools/MSVC/14.44.35207/include",
               "C:/Program Files (x86)/Windows Kits/10/Include/10.0.26100.0/ucrt",
               "C:/Program Files (x86)/Windows Kits/10/Include/10.0.26100.0/shared",
               "C:/Program Files (x86)/Windows Kits/10/Include/10.0.26100.0/um"
                ...
                "/link",
                ...
                "/LIBPATH:C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Tools/MSVC/14.50.35717/lib/x64",
                "/LIBPATH:C:/Program Files (x86)/Windows Kits/10/Lib/10.0.26100.0/ucrt/x64",
                "/LIBPATH:C:/Program Files (x86)/Windows Kits/10/Lib/10.0.26100.0/um/x64",
                "ucrt.lib",
                "vcruntime.lib",
```
- the above addtions cleared out `error LNK2019` from missing generic C / C++ libs, still some linker issues with some Vulkan symbols:
```main.obj : error LNK2019: unresolved external symbol vkCreateInstance referenced in function main
main.obj : error LNK2019: unresolved external symbol vkDestroyInstance referenced in function main
main.obj : error LNK2019: unresolved external symbol vkGetInstanceProcAddr referenced in function vkCreateDebugUtilsMessengerEXT
```
- these resolved by linking `"vulkan-1.lib",` in `tasks.json` "args"
- finally there was
```
LINK : error LNK2001: unresolved external symbol mainCRTStartup
```
- resolved by adding `"/MD",` at the top of `tasks.json` "args"

### 10:58 WEDS 12/2/26: successful build, run and debug in rad debugger!
- now to follow https://www.howtovulkan.com/

### Thurs 12/3/26 
- updated to vulkan SDK 1.4.363.0 as recommended by  https://www.howtovulkan.com/
- had to manually update the VULKAN_SDK env var to match
- used vulkan configurator to enable vaulkan validation layers
- build and verified app is using 1.4.363.0 & validation layers
- updated `tasks.json "args"` to include flag  `"/std:c++20",` which allows for "designated initializers", the initilaization style mentioned Weds 12/2/26
- altered code to use "designated initializers", verified build.
- added SDL3 includes. 
- `SDL_Init(SDL_INIT_VIDEO)` has to go inside main() (rad debugger hit an exception that took some work to resolve)

### Tues 12/8
- getting the debug extensions and sdl extensions combined into a single std::vector to pass to the `VkInstanceCreateInfo` struct was a bear.
- projetc now builds and reports vulkan device

### Weds 12/9
- tryign to get the volk API to work
- volk fights  manually declarign vkCreateDebugUtilsMessengerEXT , so it was removed
- still some vulkan validation layer errors need to check tomorrow: VkDebug stuff is not destroyed at the proper time
- look up volk best pratcies with VkDebug stuff

### thurs 12/10
- volk & validation best practices doc
- removing the debugMessenger creation. 
```    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType  = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = &debugCallback,
        .pUserData =NULL
    };

    VkInstanceCreateInfo instanceCreateInfo{
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = &debugCreateInfo,
        .pApplicationInfo = &appInfo,
        .enabledLayerCount = 1,
        .ppEnabledLayerNames = validationLayers,
        .enabledExtensionCount = instanceExtensionCount,
        .ppEnabledExtensionNames = instanceExtensions.data(),
    };```
- the above code passes debugCreateInfo pointer to the instanceCreateInfo.pNext member, which triggers implicit validation layers on vkCreateInstance and vkDestroyInstance. This eliminates any need to manuall create a debugMessenegr function. (still need to define debugMessenger callback - we must always control how validation messages display)
- get the destroy fns in order: vkDestroy device before instance. This was the cause of the debugMessenger not being destroyed.
- created stringList.h for managing extension name strings and passing to `instanceCreateInfo.ppEnabledExtesionNames` as  `char const* const*`
- added vma creation 
- next up : Window and surface

# 12/17 
- added windows, surface, swap chain & swap chain image
- invulkan land, "image" is the bits in memory, "imageView" is the interpretation of the bits
- builds withoput error but hard to debug swapchain stuff because I'm not yet passing an image

## mon 12/21
- Depth attachment, Mesh data ( vert and index buffers)
- copied `tinyobj` and `ktx` libraries into new `external` folder 
- updated tasks.json `/I` args and `/LINK` args  to make the complier see them.
- builds without error

## tues 12/22
- added shader data buffers and sync objects
- build sucessfully
- tried to debug in rad debugger butit seemd to finish too quickly, skipping breakpoints.
    - actual cause was vulkan debuging reportign validation errors, an dexitign early
- modifed vulkan configurator Vlulkan Layers Configuration / User-Defiend Settings / Debug Action / Log Filename to be `${VULKAN_BIN}\VK_DBG_LAYER_ACTION_DEBUG_OUTPUT`
- rad debugger now shows validation layer debug reports in `Output` tab.
- next: address validation errors.