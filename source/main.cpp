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
#include <conio.h>
#define VMA_IMPLEMENTATION
#include <vma/vk_mem_alloc.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include "stringList.h"

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

/* variables ****************************/
constexpr uint32_t maxFramesInFlight{2};

VkInstance instance{VK_NULL_HANDLE};
VkDevice device{VK_NULL_HANDLE};
VkQueue queue{VK_NULL_HANDLE};
VkSurfaceKHR surface{ VK_NULL_HANDLE };
VkSwapchainKHR swapchain{ VK_NULL_HANDLE };
VkCommandPool commandPool{ VK_NULL_HANDLE };
VkPipeline pipeline{ VK_NULL_HANDLE };
VkPipelineLayout pipelineLayout{ VK_NULL_HANDLE };
VkImage depthImage;

VmaAllocator allocator{VK_NULL_HANDLE};
VmaAllocation depthImageAllocation;
VkImageView depthImageView;

VmaAllocation vBufferAllocation;
VkBuffer vBuffer;


VkResult result;
bool updateSwapchain;

std::vector<VkImage> swapchainImages;
std::vector<VkImageView> swapchainImageViews;
std::array<VkCommandBuffer,maxFramesInFlight> commandBuffers;

glm::ivec2 windowSize{};

struct Vertex {
	glm::vec3 pos;
	glm::vec3 normal;
	glm::vec2 uv;
};

struct ShaderData {
	glm::mat4 projection;
	glm::mat4 view;
	glm::mat4 model[3];
	glm::vec4 lightPos{ 0.0f, -10.0f, 10.0f, 0.0f };
	uint32_t selected{ 1 };
} shaderData{};

struct ShaderDataBuffer {
	VmaAllocation allocation{ VK_NULL_HANDLE };
	VmaAllocationInfo allocationInfo{};
	VkBuffer buffer{ VK_NULL_HANDLE };
	VkDeviceAddress deviceAddress{};
};

std::array<ShaderDataBuffer, maxFramesInFlight> shaderDataBuffers;
struct Texture {
	VmaAllocation allocation{ VK_NULL_HANDLE };
	VkImage image{ VK_NULL_HANDLE };
	VkImageView view{ VK_NULL_HANDLE };
	VkSampler sampler{ VK_NULL_HANDLE };
};
std::array<Texture, 3> textures{};

std::array<VkFence,maxFramesInFlight> fences;
std::array<VkSemaphore,maxFramesInFlight> imageAcquiredSemaphores;

std::vector<VkSemaphore> renderCompleteSemaphores;

// assets
#define MODEL "C:/code/assimp_test/assets/mesh/smooth_vase.obj"

// define vulkan debug callback fn
static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT           messageSeverity,
        VkDebugUtilsMessageTypeFlagsEXT                  messageTypes,
        const VkDebugUtilsMessengerCallbackDataEXT*      pCallbackData,
        void*                                            pUserData
){
    fprintf(stderr, "[VK Validation]:%s]\n", pCallbackData->pMessage);
//    OuputDebugStringA();
    return VK_FALSE;    // Always return VK_FALSE (VK_TRUE = calling function is aborted; reserved for layer development)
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

    StringList extensionList{0};
    list_push(&extensionList,VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    uint32_t sdlExtensionCount{0};
    char const* const* sdlExtensions{SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount)};
    for (int i=0;i<sdlExtensionCount;i++){
        list_push(&extensionList,sdlExtensions[i]);
    }

    instanceExtensionCount=extensionList.count;
    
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
        .ppEnabledExtensionNames = extensionList.items,
    };

    check_result(vkCreateInstance(&instanceCreateInfo,NULL,&instance));
    volkLoadInstance(instance);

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

    // Vulkan Memory allocator (vma)
    VmaVulkanFunctions vkFunctions{
        .vkGetInstanceProcAddr = vkGetInstanceProcAddr,
        .vkGetDeviceProcAddr = vkGetDeviceProcAddr,
        .vkCreateImage = vkCreateImage,
    };
    VmaAllocatorCreateInfo allocatorCreateInfo{
        .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
        .physicalDevice = devices[deviceIndex],
        .device = device,
        .pVulkanFunctions = &vkFunctions,
        .instance = instance
    };
    check_result(vmaCreateAllocator(&allocatorCreateInfo,&allocator));

    // window and surface

    SDL_Window*  window = SDL_CreateWindow("Vulkan 2026",1280u,720u, SDL_WINDOW_VULKAN|SDL_WINDOW_RESIZABLE);
    assert(window);
    check_result(SDL_Vulkan_CreateSurface(window,instance,nullptr,&surface));
    check_result(SDL_GetWindowSize(window,&windowSize.x, &windowSize.y ));
    VkSurfaceCapabilitiesKHR surfaceCapablities{};
    check_result(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(devices[deviceIndex],surface,&surfaceCapablities));
    VkExtent2D swapchainExtent{surfaceCapablities.currentExtent};

    // special case for Wayland operating system...
    if (surfaceCapablities.currentExtent.width == 0xFFFFFFFF){
        swapchainExtent={
            .width = static_cast<uint32_t>(windowSize.x),
            .height = static_cast<uint32_t>(windowSize.y),
        };
    }

    // swap Chain

    const VkFormat imageFormat{ VK_FORMAT_B8G8R8_SRGB};

    VkSwapchainCreateInfoKHR swapChainCreateinfo{
        .sType=VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface=surface,
        .minImageCount =surfaceCapablities.minImageCount,
        .imageFormat = imageFormat,
        .imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR,
        .imageExtent{.width=swapchainExtent.width, .height=swapchainExtent.height},
        .imageArrayLayers =1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode =VK_PRESENT_MODE_FIFO_KHR
    };

    check_result(vkCreateSwapchainKHR(device, &swapChainCreateinfo, nullptr, &swapchain));
    uint32_t imageCount{0};
    check_result(vkGetSwapchainImagesKHR(device,swapchain,&imageCount, nullptr));
    swapchainImages.resize(imageCount);
    check_result(vkGetSwapchainImagesKHR(device,swapchain,&imageCount,swapchainImages.data()));
    swapchainImages.resize(imageCount);

    for (auto i = 0; i < imageCount; i++){
        VkImageViewCreateInfo imageCreateInfo{
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .image=swapchainImages[i],
            .viewType=VK_IMAGE_VIEW_TYPE_2D,
            .format=imageFormat,
            .subresourceRange{
                .aspectMask =VK_IMAGE_ASPECT_COLOR_BIT,
                .levelCount=1,
                .layerCount=1
            }
        };
    }

    // check what depth format is actually available on the current GPU

    std::vector<VkFormat> depthFormatList{VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};
    VkFormat depthFormat{VK_FORMAT_UNDEFINED};
    for(VkFormat& format : depthFormatList){
        VkFormatProperties2 formatProperties { .sType = VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2 };
        vkGetPhysicalDeviceFormatProperties2(devices[deviceIndex], format, &formatProperties);
        if (formatProperties.formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT){
            depthFormat =format;
            break;
        }
    };

    assert(depthFormat != VK_FORMAT_UNDEFINED);

    VkImageCreateInfo depthImageCreateInfo{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = depthFormat,
        .extent{.width=static_cast<uint32_t>(windowSize.x),.height= static_cast<uint32_t>(windowSize.y),.depth=1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples= VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };

    VmaAllocationCreateInfo allocationCreateInfo{
        .flags =VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
        .usage =VMA_MEMORY_USAGE_AUTO,
    };
    check_result(vmaCreateImage(allocator, &depthImageCreateInfo, &allocationCreateInfo, &depthImage, &depthImageAllocation,nullptr ));
    
    VkImageViewCreateInfo depthViewCreateinfo{
        .sType= VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = depthImage,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = depthFormat,
        .subresourceRange{
            .aspectMask=VK_IMAGE_ASPECT_DEPTH_BIT,
            .levelCount =1,
            .layerCount =1,
        } 
    };
    check_result(vkCreateImageView(device,&depthViewCreateinfo, nullptr,&depthImageView));

    //mesh data
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    check_result(tinyobj::LoadObj(&attrib, &shapes,&materials, nullptr,nullptr, MODEL));
    const VkDeviceSize indexCount{ shapes[0].mesh.indices.size()};
    std::vector<Vertex> vertices{};
    std::vector<uint16_t> indices{};

    //vert and index data
    for(auto& index : shapes[0].mesh.indices){
        Vertex v{
            .pos{ attrib.vertices[index.vertex_index * 3] },
            .normal{attrib.normals[index.normal_index * 3]},
            .uv{ attrib.texcoords[index.texcoord_index * 3]}
        };
        vertices.push_back(v);
        indices.push_back(indices.size());
    }
    VkDeviceSize vBuffSize{ sizeof(Vertex) * vertices.size()};
    VkDeviceSize iBuffSize{ sizeof(uint16_t) * indices.size()};
    VkBufferCreateInfo bufferCreateInfo{
        .flags = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,\
        .size =vBuffSize+iBuffSize,
        .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
    };
    VmaAllocationCreateInfo vBufferAllocCreateInfo{
        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT| VMA_ALLOCATION_CREATE_MAPPED_BIT,
        .usage = VMA_MEMORY_USAGE_AUTO
    };
    VmaAllocationInfo vBufferAllocInfo{};
    check_result(vmaCreateBuffer(allocator,&bufferCreateInfo, &vBufferAllocCreateInfo, &vBuffer, &vBufferAllocation, &vBufferAllocInfo));
    memcpy(vBufferAllocInfo.pMappedData, vertices.data(), vBuffSize);
    memcpy( ( (char*)vBufferAllocInfo.pMappedData )+vBuffSize,indices.data(), iBuffSize);

    // next: shader data buffers
    for (auto i= 0; i< maxFramesInFlight;i++){
        VkBufferCreateInfo uBufferCreateInfo{
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = sizeof(shaderData),
            .usage = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT|VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
        };
        VmaAllocationCreateInfo uBufferAllocCreateInfo{
            .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT|VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT|VMA_ALLOCATION_CREATE_MAPPED_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO
        };
        check_result(vmaCreateBuffer(allocator,&uBufferCreateInfo,&uBufferAllocCreateInfo, &shaderDataBuffers[i].buffer, &shaderDataBuffers[i].allocation, &shaderDataBuffers[i].allocationInfo));
        VkBufferDeviceAddressInfo uBufferDeviceAdressInfo{
            .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
            .buffer = shaderDataBuffers[i].buffer
        };
        shaderDataBuffers[i].deviceAddress = vkGetBufferDeviceAddress(device,&uBufferDeviceAdressInfo);
    }
    // SYNC OBJECTS
    VkSemaphoreCreateInfo semaphoreCreateInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkFenceCreateInfo fenceCreateInfo{
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .flags =  VK_FENCE_CREATE_SIGNALED_BIT
    };

    for(auto i = 0; i< maxFramesInFlight; i++){
        check_result(vkCreateFence(device,&fenceCreateInfo,nullptr,&fences[i]));
        check_result(vkCreateSemaphore(device,&semaphoreCreateInfo,nullptr,&imageAcquiredSemaphores[i]));
    }

    renderCompleteSemaphores.resize(swapchainImages.size());
    for(auto& semaphore : renderCompleteSemaphores){
        check_result(vkCreateSemaphore(device,&semaphoreCreateInfo,nullptr, &semaphore));
    }

    // nect: command pool

    /*********************************************************************************
     * 
     * render loop goes here
     * 
    **********************************************************************************/
    printf("\n\nM4 render loop goes here...\n\n");

    //SDL_DestroyWindow(window);
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
    SDL_Quit();
    vkDestroyDevice(device, nullptr);
    vkDestroyInstance(instance,NULL);
    printf("M4 shutdown ended.\n");
    printf("Press key to continue\n");
    _getch();
    return EXIT_SUCCESS;
}

