# volk and validation
When using **[volk](https://github.com)**, the most important rule is **strictly following the loader initialization sequence so function pointers route through the validation layer's dispatch chain** rather than jumping straight to the GPU driver.

### 1. Volk Initialization & Dispatch Chain Rules
*   **Do not link `vulkan-1.lib` alongside `volk`.** Linking the static Vulkan loader causes symbol redefinition conflicts and bypasses `volk`'s dynamic function pointer table. Include `volk.h` *before* any platform or windowing headers (such as `SDL3/SDL_vulkan.h`), and ensure `VK_NO_PROTOTYPES` is defined globally (or let `volk.h` define it).
*   **Follow the exact loading order.** If you skip `volkLoadInstance` or call functions before loading them, pointers remain `NULL` (causing `0x0` access violations) or skip active layers:
    1.  `volkInitialize()` — loads global entry points (`vkCreateInstance`, `vkEnumerateInstanceLayerProperties`, etc.).
    2.  Enumerate layers/extensions and call `vkCreateInstance(&createInfo, nullptr, &instance)` with `"VK_LAYER_KHRONOS_validation"` and `VK_EXT_DEBUG_UTILS_EXTENSION_NAME` enabled.
    3.  `volkLoadInstance(instance)` — populates instance-level pointers *and* extension functions like `vkCreateDebugUtilsMessengerEXT`.
    4.  `vkCreateDebugUtilsMessengerEXT(...)` — safe to call immediately after `volkLoadInstance`.
    5.  `vkCreateDevice(...)` followed by `volkLoadDevice(device)` — overwrites device-level pointers so they route through the validation layer before hitting the ICD. *(Note: If you manage multiple `VkDevice` instances, use `volkLoadInstanceOnly` and `volkLoadDeviceTable` instead of global pointers.)*

### 2. Instance Creation & Debug Messenger Setup
*   **Validate `vkCreateInstance` and `vkDestroyInstance` itself.** Because the persistent `VkDebugUtilsMessengerEXT` can only be created *after* `vkCreateInstance` and must be destroyed *before* `vkDestroyInstance`, chain a populated `VkDebugUtilsMessengerCreateInfoEXT` struct into `VkInstanceCreateInfo::pNext`. This catches errors occurring during instance creation and teardown.
*   **Verify layer and extension availability before enabling.** Query `vkEnumerateInstanceLayerProperties` and `vkEnumerateInstanceExtensionProperties` at runtime. If a user or test machine does not have the Vulkan SDK installed, hard-requiring `VK_LAYER_KHRONOS_validation` will cause `vkCreateInstance` to fail with `VK_ERROR_LAYER_NOT_PRESENT`.
*   **Always return `VK_FALSE` from your debug callback.** Returning `VK_TRUE` tells the layer to abort the intercepted Vulkan call with `VK_ERROR_VALIDATION_FAILED_EXT`, which is reserved for testing the validation layers themselves.

### 3. Configuring Validation Features Effectively
*   **Toggle layers externally during iteration via [Vulkan Configurator (vkconfig)](https://lunarg.com).** Rather than recompiling every time you want to toggle heavy checks, use `vkconfig` (or the `VK_LAYER_ENABLES` environment variable) to switch presets on the fly.
*   **Enable specialized validation objects selectively.** Turning on every check at once severely degrades frame times. Run **Core Checks** continuously, and toggle these on periodically:
    *   **Synchronization Validation:** Catches missing or mistimed pipeline barriers, semaphores, and layout transitions (data hazards).
    *   **Best Practices Validation:** Flags suboptimal API usage, performance pitfalls, and vendor-specific warnings (such as NVIDIA/AMD/Arm recommendations).
    *   **GPU-Assisted Validation (GPU-AV):** Instruments SPIR-V shaders to catch out-of-bounds descriptor indexing and invalid buffer device addresses at runtime.
*   **Programmatic layer settings (`VK_EXT_layer_settings`).** If you want fine-grained control baked into your debug builds without relying on `vkconfig`, pass `VkLayerSettingEXT` structs via `VkLayerSettingsCreateInfoEXT` in `VkInstanceCreateInfo::pNext`.

### 4. Debugging Workflow
*   **Name your Vulkan objects.** Use `vkSetDebugUtilsObjectNameEXT` (loaded automatically by `volkLoadInstance` / `volkLoadDevice` when `VK_EXT_debug_utils` is active) to tag buffers, images, pipelines, and command buffers. Validation errors will print your custom names instead of raw hex handles.
*   **Fix the first error first.** A single invalid state early in a frame often triggers a cascade of downstream VUID errors; resolving the first message frequently clears dozens of subsequent warnings.
*   **Trigger a debugger breakpoint on errors.** Inside your debug callback, insert `__debugbreak()` (on MSVC) when `messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT`. Because validation intercepts calls synchronously on the calling thread, the call stack will point directly to the exact line of C/C++ code that issued the invalid command.
