#define VOLK_IMPLEMENTATION
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <volk/volk.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <array>
#include <string>
#include <iostream>
#include <filesystem>

#define VMA_IMPLEMENTATION
#include <vma/vk_mem_alloc.h>

#include "m4_vulkan_utils.h"



/* variables ****************************/
VkInstance instance{VK_NULL_HANDLE};
VkResult result;
VkDevice device{VK_NULL_HANDLE};
VkQueue queue{VK_NULL_HANDLE};
bool updateSwapchain;

// define vulkan debug callback fn
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT           messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT                  messageTypes,
        const VkDebugUtilsMessengerCallbackDataEXT*      pCallbackData,
        void*                                            pUserData
){
    fprintf(stderr, "[Vulkan Validation]:%s]\n", pCallbackData->pMessage);
    return VK_FALSE;    // Always return VK_FALSE (VK_TRUE = calling function is aborted; reserved for layer development)
}

void DestroyDebugUtilsMessengerEXT(
    VkInstance instance,
    VkDebugUtilsMessengerEXT debugMessenger,
    const VkAllocationCallbacks* pAllocator
){

    PFN_vkDestroyDebugUtilsMessengerEXT func = (PFN_vkDestroyDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");

    if (func != NULL){
        func(instance,debugMessenger,pAllocator);
    }

}

static inline void check_result(VkResult result) {
	if (result != VK_SUCCESS) {
		std::cerr << "Vulkan call returned an error (" << result << ")\n";
		exit(result);
	}
}
static inline void chkSwapchain(VkResult result) {
	if (result < VK_SUCCESS) {
		if (result == VK_ERROR_OUT_OF_DATE_KHR) {
			updateSwapchain = true;
			return;
		}
		std::cerr << "Vulkan call returned an error (" << result << ")\n";
		exit(result);
	}
}
static inline void check_result(bool result) {
	if (!result) {
		std::cerr << "Call returned an error\n";
		exit(result);
	}
}


int main(int argc, char* argv[]) {
    //so I can see some result
    printf("M4 How To Vulkan\n");


    // Initialize SDL video
    check_result(SDL_Init(SDL_INIT_VIDEO));
    check_result(SDL_Vulkan_LoadLibrary(NULL));
    volkInitialize();



    // Vulkan always starts with the vulkan application instance
    VkApplicationInfo appInfo{
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "M4 How to Vulkan",
        .apiVersion = VK_API_VERSION_1_3
    };

    // Enable Vulkan Validation Layer and debug extension

    const char* validationLayers[] = {"VK_LAYER_KHRONOS_validation"};

    // need to combine debug extenstions with SDL extensions
    uint32_t instanceExtensionCount{0};
    std::vector<const char*> instanceExtensions = {
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME 
    };

    uint32_t sdlExtensionCount{0};
    char const* const* sdlExtensions{SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount)};
    for (int i=0;i<sdlExtensionCount;i++){
        instanceExtensions.push_back(sdlExtensions[i]);
    }

    instanceExtensionCount=instanceExtensions.size();
    
    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{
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
    };

    check_result(vkCreateInstance(&instanceCreateInfo,NULL,&instance));
    volkLoadInstance(instance);

    //Create the persistant debug messenger
    VkDebugUtilsMessengerEXT debugMessenger;
    if (vkCreateDebugUtilsMessengerEXT(instance,&debugCreateInfo, NULL, &debugMessenger)!= VK_SUCCESS) {
        fprintf(stderr,"Failed to set up debug messenger!\n");
        return EXIT_FAILURE;
    }

    // enumerate physical vulkan devices and select one
    uint32_t deviceCount{0};
    check_result(vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr));
    std::vector<VkPhysicalDevice> devices(deviceCount);
    check_result(vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()));

    //implicitly choose device 0, optionally pass device index as arg

    uint32_t deviceIndex{0};
    // if(argc>1){
    //     deviceIndex= std::stoi(argv[1]);
    //     assert(deviceIndex < deviceCount);
    // }

    //device info
    VkPhysicalDeviceProperties2 deviceProperties{.sType= VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    vkGetPhysicalDeviceProperties2(devices[deviceIndex],&deviceProperties);
    std::cout << "selected device: " << deviceProperties.properties.deviceName << "\n";

    //que family for graphics
    uint32_t queueFamilyCount{0};
    vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex],&queueFamilyCount, nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);

    vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex],&queueFamilyCount, queueFamilies.data());
    uint32_t queueFamily{0};
    for (size_t i=0; i<queueFamilies.size(); i++){
        if(queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT){
            queueFamily=i;
            break;
        }
    }

    // Initialize SDL video
    if (! SDL_Vulkan_GetPresentationSupport(instance,devices[deviceIndex], queueFamily)){
        printf("failed SDL_Vulkan_GetPresentationSupport(instance, devices[%d],queueFamily)\n", deviceIndex);
    }
    //logical device
    
    const float qfpriorites{0};
    VkDeviceQueueCreateInfo queueCreateInfo{
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = queueFamily,
        .queueCount = 1,
        .pQueuePriorities = &qfpriorites,      
    };
    VkPhysicalDeviceFeatures enabledVk10Features{ .samplerAnisotropy = VK_TRUE};
    VkPhysicalDeviceVulkan12Features enabledVK12Features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .descriptorIndexing = true,
        .shaderSampledImageArrayNonUniformIndexing = true,
        .descriptorBindingVariableDescriptorCount = true,
        .runtimeDescriptorArray = true,
        .bufferDeviceAddress=true
    };
    VkPhysicalDeviceVulkan13Features enabledVK13Features{
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = &enabledVK12Features,
        .synchronization2=true,
        .dynamicRendering =true,
    };
    const std::vector<const char*> deviceExtensions{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    VkDeviceCreateInfo deviceCreateInfo{
        .sType =  VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &enabledVK13Features,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queueCreateInfo,
        .enabledExtensionCount =  static_cast<uint32_t>(deviceExtensions.size()),
        .ppEnabledExtensionNames = deviceExtensions.data(),
        .pEnabledFeatures = &enabledVk10Features
    };

    check_result(vkCreateDevice(devices[deviceIndex],&deviceCreateInfo,nullptr,&device));
    vkGetDeviceQueue(device, queueFamily, 0, &queue);
    std::cout << "logical device: " << devices[deviceIndex] << "\n";

    //vma

    


    /*********************************************************************************
     * 
     * render loop goes here
     * 
    **********************************************************************************/
    printf("\n\nM4 render loop goes here...\n\n");

    //SDL_DestroyWindow(window);
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
    SDL_Quit();
    // cleanup ( Destroy messenger BEFORE destroying the vulkan instance )
    DestroyDebugUtilsMessengerEXT(instance, debugMessenger, NULL);
    vkDestroyInstance(instance,NULL);
    printf("M4 everythign has shut down\n");
    return EXIT_SUCCESS;
}

