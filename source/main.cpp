#include <stdio.h>
#include <stdlib.h>
#include <vulkan/vulkan.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include "m4_vulkan_utils.h"
#include <assert.h>
#include <iostream>

/* variables ****************************/
VkInstance instance{VK_NULL_HANDLE};
VkResult result;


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

//Proxy functions to dynamically load and call the extension functions
VkResult vkCreateDebugUtilsMessengerEXT(
    VkInstance instance,
    const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDebugUtilsMessengerEXT* pDebugMessenger
){
    PFN_vkCreateDebugUtilsMessengerEXT func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");

    if (func != NULL){
        return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
    }

    return VK_ERROR_EXTENSION_NOT_PRESENT;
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



int main(int argc, char* argv[]) {
    //so I can see some result
    printf("M4 How To Vulkan\n");


    // Initialize SDL video
    CHECK_BOOL_RESULT(SDL_Init(SDL_INIT_VIDEO),"SDL_Init");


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

    CHECK_VK_RESULT(vkCreateInstance(&instanceCreateInfo,NULL,&instance),"vkCreateInstance");

    // Create the persistant debug messenger
    VkDebugUtilsMessengerEXT debugMessenger;
    if (vkCreateDebugUtilsMessengerEXT(instance,&debugCreateInfo, NULL, &debugMessenger)!= VK_SUCCESS) {
        fprintf(stderr,"Failed to set up debug messenger!\n");
        return EXIT_FAILURE;
    }

    // enumerate physical vulkan devices and select one
    uint32_t deviceCount{0};
    CHECK_VK_RESULT(vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr),"vkEnumeratePhysicalDevices");
    std::vector<VkPhysicalDevice> devices(deviceCount);
    CHECK_VK_RESULT(vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data()),"vkEnumeratePhysicalDevices");

    //implicitly choose device 0, optionally pass device index as arg

    uint32_t deviceIndex{0};
    if(argc>1){
        deviceIndex= std::stoi(argv[1]);
        assert(deviceIndex < deviceCount);
    }

    //device info
    VkPhysicalDeviceProperties2 deviceProperties{.sType= VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    vkGetPhysicalDeviceProperties2(devices[deviceIndex],&deviceProperties);
    std::cout << "selected device: " << deviceProperties.properties.deviceName << "\n";

    //que family for graphics
    uint32_t queueFamilyCount{0};
    vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceIndex],&queueFamilyCount, nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(devices[deviceCount],&queueFamilyCount, queueFamilies.data());
    uint32_t queueFamily{0};
    for (size_t i=0; i<queueFamilies.size(); i++){
        if(queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT){
            queueFamily=i;
            break;
        }
    }

        // Initialize SDL video
    CHECK_BOOL_RESULT(SDL_Vulkan_GetPresentationSupport(instance,devices[deviceIndex], queueFamily),"SDL_Vulkan_GetPresentationSupport");
    
    //logical device



    /*********************************************************************************
     * 
     * render loop goes here
     * 
    **********************************************************************************/
    printf("M4 render loop goes here");

    //SDL_DestroyWindow(window);
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
    SDL_Quit();
    // cleanup ( Destroy messenger BEFORE destroying the vulkan instance )
    
    DestroyDebugUtilsMessengerEXT(instance, debugMessenger, NULL);
    vkDestroyInstance(instance,NULL);
    SDL_Quit();
    
    return EXIT_SUCCESS;
}

