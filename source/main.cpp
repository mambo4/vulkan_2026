#include <stdio.h>
#include <stdlib.h>
#include <vulkan/vulkan.h>
/*

firts attempts at vulkan and c

*/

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

// // Helper to populate the messenger create info (reused for instance creation and messenger creation)
// void populateDebugMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT* createInfo){
//     *createInfo = (VkDebugUtilsMessengerCreateInfoEXT){
//          .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
//          .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
//          .messageType  = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT,VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
//          .pfnUserCallback = debugCallback,
//          .pUserData =NULL
//     };
// }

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



int main(void) {
    //so I can see some result
    printf("M4 C Vulkan Tests\n");

    // Enable Vulkan Validation Layer and debug extension

    const char* validationLayers[] = {"VK_LAYER_KHRONOS_validation"};
    const char* extensions[] = { VK_EXT_DEBUG_UTILS_EXTENSION_NAME}; // "VK_EXT_utils"

    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Vulkan C Debug";
    appInfo.applicationVersion = VK_MAKE_VERSION(1,0,0);
    appInfo.apiVersion = VK_API_VERSION_1_3;


    // Chaining debugCreateInfo to pNext allows catching errors during vkCreateInstance & vkDestroyInstance

    VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo={};
    debugCreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    debugCreateInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    debugCreateInfo.messageType  = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT,VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    debugCreateInfo.pfnUserCallback = &debugCallback;
    debugCreateInfo.pUserData =NULL;


    VkInstanceCreateInfo vk_instance_CreateInfo = {};
    vk_instance_CreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    vk_instance_CreateInfo.pNext = &debugCreateInfo;
    vk_instance_CreateInfo.pApplicationInfo = &appInfo;
    vk_instance_CreateInfo.enabledLayerCount = 1;
    vk_instance_CreateInfo.ppEnabledLayerNames = validationLayers;
    vk_instance_CreateInfo.enabledExtensionCount = 1;
    vk_instance_CreateInfo.ppEnabledExtensionNames = extensions;

    VkInstance instance;
    if (vkCreateInstance(&vk_instance_CreateInfo, NULL, &instance) != VK_SUCCESS){
        fprintf(stderr, "Failed to create Vulkan istance!\n");
    }

    // Create the persistant debug messenger
    VkDebugUtilsMessengerEXT debugMessenger;
    if (vkCreateDebugUtilsMessengerEXT(instance,&debugCreateInfo, NULL, &debugMessenger)!= VK_SUCCESS) {
        fprintf(stderr,"Failed to set up debug messenger!\n");
        return EXIT_FAILURE;
    }

    /*********************************************************************************
     * 
     * render loop goes here
     * 
    **********************************************************************************/
    printf("M4 render loop goes here");
    // cleanup ( Destroy messenger BEFORE destroying the vulkan instance )

    DestroyDebugUtilsMessengerEXT(instance, debugMessenger, NULL);
    vkDestroyInstance(instance,NULL);

    return EXIT_SUCCESS;
}

