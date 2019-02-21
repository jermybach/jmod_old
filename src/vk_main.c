#include "vk_main.h"
#include "config.h"
#include "linmath.h"
#include "v_window.h"
#include "i_system.h"
#include <vulkan/vulkan.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <string.h>
#include <assert.h>

#ifdef __USE_VK_RENDERER

void VK_InitGraphics(void);
void VK_ShutdownGraphics(void);

void VK_InitSwapChain(void);
void VK_ShutdownSwapChain(void);

void VK_Init(void)
{
    VK_InitGraphics();
    VK_InitSwapChain();
}
void VK_Shutdown(void)
{
    VK_ShutdownSwapChain();
    VK_ShutdownGraphics();
}

void VK_BeginFrame(void)
{

}

static const char* g_vkNecessaryLayers[] = {
	"VK_LAYER_LUNARG_standard_validation",
};
static const char* g_vkNecessaryDeviceExtensions[] = {
	VK_KHR_SWAPCHAIN_EXTENSION_NAME
};

static const VkAllocationCallbacks* g_vkAllocator;

VkInstance 		    g_vkInstance;
VkSurfaceKHR 		g_vkSurface;
VkPhysicalDevice 	g_vkPhysicalDevice;
VkDevice		    g_vkDevice;
VkQueue			    g_vkGraphicsQueue;
VkQueue			    g_vkPresentQueue;
VkBool32			g_vkSeperateGraphicsPresentQueue;
VkSwapchainKHR      g_vkSwapchain;

uint32_t            g_vkSwapchainImageCount;
VkImage*            g_vkSwapchainImages;

VkFormat            g_vkFormat;
VkExtent2D          g_vkSwapchainExtent;
VkColorSpaceKHR     g_vkColorSpace;

#define FRAME_LAG 2
VkFence g_vkFences[FRAME_LAG];
VkSemaphore g_vkImageAcquiredSemaphores[FRAME_LAG];
VkSemaphore g_vkDrawCompleteSemaphores[FRAME_LAG];
VkSemaphore g_vkImageOwnershipSemaphores[FRAME_LAG];
VkPhysicalDeviceMemoryProperties g_vkGPUMemoryProperties;
uint32_t g_vkFrameIndex = 0;

VkDebugUtilsMessengerEXT g_vkDebugMessenger;
VKAPI_ATTR VkBool32 VKAPI_CALL __VK_DebugCallback( // Forward declare debug callback
	VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
	VkDebugUtilsMessageTypeFlagsEXT messageType,
	const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
	void* pUserData);

VkResult VKAPI_loadedfnptr_CreateDebugUtilsMessengerEXT(
	VkInstance instance,
	const VkDebugUtilsMessengerCreateInfoEXT * pCreateInfo,
	const VkAllocationCallbacks * pAllocator,
	VkDebugUtilsMessengerEXT * pDebugMessenger);
void VKAPI_loadedfnptr_DestroyDebugUtilsMessengerEXT(
	VkInstance instance,
	VkDebugUtilsMessengerEXT debugMessenger,
	const VkAllocationCallbacks* pAllocator);


struct QueueFamilyIndices {
	uint32_t graphicsFamily;
	uint32_t presentFamily;

	VkBool32 hasGraphicsFamily;
	VkBool32 hasPresentFamily;
};
static struct QueueFamilyIndices g_vkQueueFamilyIndices;

struct SwapChainSupportDetails {
	VkSurfaceCapabilitiesKHR capabilities;
	VkSurfaceFormatKHR* formats;
	VkPresentModeKHR* presentModes;
};
static struct SwapChainSupportDetails g_vkSwapChainSupportDetails;

void VK_InitGraphics(void)
{
	g_vkAllocator = NULL;

	//
	// Query available instance layers. Debug is the only necessary one
	//
	VkLayerProperties* validationLayers;
	uint32_t validationLayerCount;

	vkEnumerateInstanceLayerProperties(&validationLayerCount, NULL);
    validationLayers = (VkLayerProperties*)malloc(sizeof(VkLayerProperties) * validationLayerCount);
	vkEnumerateInstanceLayerProperties(&validationLayerCount, validationLayers);

	for (int a = 0; a < COUNT_OF(g_vkNecessaryLayers); a++) {
		VkBool32 layerFound = VK_FALSE;

		for (int b = 0; b < validationLayerCount; b++) {
			if (strcmp(validationLayers[b].layerName,
				   g_vkNecessaryLayers[a]
				  ) == 0
			   ) {
				layerFound = VK_TRUE;
				break;
			}
		}
		if (!layerFound) { Printf("Unable to find necessary layer!"); exit(-1); }
	}


	//
	// Query instance extensions
	//
	uint32_t supportedExtensionCount;
	VkExtensionProperties* supportedExtensionProperties;

	uint32_t requiredExtensionCount;
	const char **requiredExtensions; // pointer to array of arrays of chars

	vkEnumerateInstanceExtensionProperties(NULL, &supportedExtensionCount, NULL);
	supportedExtensionProperties = (VkExtensionProperties*)malloc(sizeof(VkExtensionProperties) * supportedExtensionCount);
	vkEnumerateInstanceExtensionProperties(NULL, &supportedExtensionCount, supportedExtensionProperties);

	const int applicationRequestedInstanceExtensionCount = 1;

	SDL_Vulkan_GetInstanceExtensions(gv_Window, &requiredExtensionCount, NULL);
	requiredExtensions = (const char**) malloc(sizeof(const char*) * (requiredExtensionCount + applicationRequestedInstanceExtensionCount));
	SDL_Vulkan_GetInstanceExtensions(gv_Window, &requiredExtensionCount, requiredExtensions);

	requiredExtensions[requiredExtensionCount] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

	Printf("Required instance extensions: %d", requiredExtensionCount + applicationRequestedInstanceExtensionCount);
	for (int i = 0; i < requiredExtensionCount + applicationRequestedInstanceExtensionCount; i++) {
		VkBool32 extensionFound = VK_FALSE;

		for (int x = 0; x < supportedExtensionCount; x++) {
			if (strcmp(supportedExtensionProperties[x].extensionName, requiredExtensions[i]) == 0) {
				extensionFound = VK_TRUE;
			}
		}
		if (extensionFound == VK_TRUE) Printf("[FOUND]     %s", requiredExtensions[i]);
		else {
			Printf("[NOT FOUND] %s");
			exit(-1);
		}
	}

	//
	// Create Vulkan Instance
	//
	VkApplicationInfo application_info;
	memset(&application_info,0,sizeof(VkApplicationInfo));
	application_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	application_info.pEngineName = "jeremysmod";
	application_info.engineVersion = VK_MAKE_VERSION(0, 1, 0);
	application_info.pApplicationName = application_info.pEngineName;
	application_info.applicationVersion = application_info.engineVersion;
	application_info.apiVersion = VK_API_VERSION_1_0;

	VkInstanceCreateInfo instance_create_info;
	memset(&instance_create_info,0,sizeof(VkInstanceCreateInfo));
	instance_create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	instance_create_info.pApplicationInfo = &application_info;

	instance_create_info.ppEnabledLayerNames = g_vkNecessaryLayers;
	instance_create_info.enabledLayerCount = COUNT_OF(g_vkNecessaryLayers);

	instance_create_info.ppEnabledExtensionNames = requiredExtensions;
	instance_create_info.enabledExtensionCount = requiredExtensionCount + applicationRequestedInstanceExtensionCount;

	vkCreateInstance(&instance_create_info, g_vkAllocator, &g_vkInstance);

	VkDebugUtilsMessengerCreateInfoEXT debug_messenger_create_info;
	memset(&debug_messenger_create_info,0,sizeof(VkDebugUtilsMessengerCreateInfoEXT));
	debug_messenger_create_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
	debug_messenger_create_info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
	debug_messenger_create_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
	debug_messenger_create_info.pfnUserCallback = __VK_DebugCallback;
	debug_messenger_create_info.pUserData = NULL;

	//
	// Debug Utilities here (Messenger)
	//
	VKAPI_loadedfnptr_CreateDebugUtilsMessengerEXT(g_vkInstance, &debug_messenger_create_info, NULL, &g_vkDebugMessenger);

	//
	// Create Vulkan Surface
	//
	SDL_Vulkan_CreateSurface(gv_Window, g_vkInstance, &g_vkSurface);

	//
	// Get physical device
	//
	uint32_t physicalDeviceCount;
	VkPhysicalDevice* physicalDevices;

	struct QueueFamilyIndices* physicalDevicesQueues;

	uint32_t* physicalDeviceScores;

	vkEnumeratePhysicalDevices(g_vkInstance, &physicalDeviceCount, NULL);
	if (physicalDeviceCount == 0) exit(-69);
	physicalDevices = malloc(sizeof(VkPhysicalDevice) * physicalDeviceCount);
	vkEnumeratePhysicalDevices(g_vkInstance, &physicalDeviceCount, physicalDevices);

	physicalDevicesQueues = (struct QueueFamilyIndices*)malloc(sizeof(struct QueueFamilyIndices) * physicalDeviceCount);
	memset(physicalDevicesQueues, 0, sizeof(struct QueueFamilyIndices) * physicalDeviceCount);

	//
	// TODO: Physical Device Scoring
	// Each device begins at 1000, and its features are then ranked by capabilities.
	//
	physicalDeviceScores = (uint32_t*)malloc(sizeof(uint32_t) * physicalDeviceCount);
	for (uint32_t x = 0; x < physicalDeviceCount; x++) physicalDeviceScores[x] = 1000;

	g_vkPhysicalDevice = NULL;

	int selectedGPU = 0;

	for (int i = 0; i < physicalDeviceCount; i++) {
		Printf("Checking device [%d] for suitability", i);
		//
		// Check if current device is suitable
		//
		VkPhysicalDeviceProperties device_properties;
		VkPhysicalDeviceFeatures device_features;

		vkGetPhysicalDeviceProperties(physicalDevices[i], &device_properties);
		vkGetPhysicalDeviceFeatures(physicalDevices[i], &device_features);

		// TODO: Implement a GPU ranking system here to select optional GPU, and allow users to switch while in-game.
		Printf("    Device: %s\n    Driver Version: %d.%d.%d", device_properties.deviceName,
			VK_VERSION_MAJOR(device_properties.driverVersion),
			VK_VERSION_MINOR(device_properties.driverVersion),
			VK_VERSION_PATCH(device_properties.driverVersion)
		);
		{
			//
			// Init g_vkQueueFamilyIndices
			//
			uint32_t queueFamilyCount = 0;

			vkGetPhysicalDeviceQueueFamilyProperties(physicalDevices[i], &queueFamilyCount, NULL);
			VkQueueFamilyProperties* queue_families =
				(VkQueueFamilyProperties*)malloc(sizeof(VkQueueFamilyProperties) * queueFamilyCount);
			vkGetPhysicalDeviceQueueFamilyProperties(physicalDevices[i], &queueFamilyCount, queue_families);

			physicalDevicesQueues[i].graphicsFamily = 0;
			physicalDevicesQueues[i].hasGraphicsFamily = VK_FALSE;
			physicalDevicesQueues[i].presentFamily = 0;
			physicalDevicesQueues[i].hasPresentFamily = VK_FALSE;

			for (size_t z = 0; z < queueFamilyCount; z++) {
				VkBool32 presentSupport = VK_FALSE;
				vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevices[i], z, g_vkSurface, &presentSupport);

				if (queue_families[z].queueCount > 0 && queue_families[z].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
					physicalDevicesQueues[i].hasGraphicsFamily = VK_TRUE;
					physicalDevicesQueues[i].graphicsFamily = z;
				}
				if (queue_families[z].queueCount > 0 && presentSupport) {
					physicalDevicesQueues[i].hasPresentFamily = VK_TRUE;
					physicalDevicesQueues[i].presentFamily = z;
				}

				if (physicalDevicesQueues[i].hasGraphicsFamily == VK_TRUE) break;
			}
			if (physicalDevicesQueues[i].hasGraphicsFamily && physicalDevicesQueues[i].hasPresentFamily)
				Printf(
					"Found Family Queues\n    Graphics Family Queue Index: %d\n    Present Family Queue Index: %d",
					physicalDevicesQueues[i].graphicsFamily,
					physicalDevicesQueues[i].hasPresentFamily );
		}

		VkBool32 extensionsSupported = VK_FALSE; // CheckDeviceExtensionSupport(physicalDevices[i]);
		{
			//
			// Check if necessary extensions are supported
			//
			uint32_t deviceExtensionCount = 0;
			VkExtensionProperties* deviceExtensionProperties;

			vkEnumerateDeviceExtensionProperties(physicalDevices[i], NULL, &deviceExtensionCount, NULL);
			deviceExtensionProperties = (VkExtensionProperties*)malloc(sizeof(VkExtensionProperties)*deviceExtensionCount);
			vkEnumerateDeviceExtensionProperties(physicalDevices[i], NULL, &deviceExtensionCount, deviceExtensionProperties);

			VkBool32 foundDeviceExtensions = VK_TRUE;

			Printf("Searching for necessary device extensions: %d needed, %d available", COUNT_OF(g_vkNecessaryDeviceExtensions), deviceExtensionCount);

			for (int x = 0; x < COUNT_OF(g_vkNecessaryDeviceExtensions); x++) {
				VkBool32 foundThisExtension = VK_FALSE;

				for (int y = 0; y < deviceExtensionCount; y++) {
					if (strcmp(g_vkNecessaryDeviceExtensions[x], deviceExtensionProperties[y].extensionName) == 0) {
						foundThisExtension = VK_TRUE;
					}
				}

				if (foundThisExtension) {
					Printf("[FOUND]     %s", requiredExtensions[x]);
				} else {
					Printf("[NOT FOUND] %s", requiredExtensions[x]);
					foundDeviceExtensions = VK_FALSE;
				}
			}

		}
		VkBool32 swapChainAdequate = VK_FALSE;
		/*if (extensionsSupported) {
			struct SwapChainSupportDetails details = QuerySwapChainSupport(physicalDevices[i]);
			swapChainAdequate = (!details.formats.empty()) && (!details.presentModes.empty());
		}*/

		VkPhysicalDeviceFeatures supportedFeatures;
		vkGetPhysicalDeviceFeatures(physicalDevices[i], &supportedFeatures);

		if (physicalDevicesQueues[i].hasGraphicsFamily
			&& physicalDevicesQueues[i].hasPresentFamily
			&& extensionsSupported
			&& swapChainAdequate
			&& supportedFeatures.samplerAnisotropy) {
				// TODO: Assign GPU score
				selectedGPU = i;
			}
	}

	// TODO: Select best GPU score, assign below.

	g_vkPhysicalDevice = physicalDevices[selectedGPU];
	g_vkQueueFamilyIndices = physicalDevicesQueues[selectedGPU];

	VkPhysicalDeviceProperties device_properties;
	vkGetPhysicalDeviceProperties(g_vkPhysicalDevice, &device_properties);

	Printf("Using graphics card [%d]: %s", selectedGPU, device_properties.deviceName);
	g_vkSeperateGraphicsPresentQueue = (g_vkQueueFamilyIndices.graphicsFamily == g_vkQueueFamilyIndices.presentFamily);

	//
	// Device Creation
	//
	VkDeviceQueueCreateInfo queueCreateInfos[2];
	memset(&queueCreateInfos,0,sizeof(VkDeviceCreateInfo) * 2);

	uint32_t uniqueQueueFamilies[2] = {g_vkQueueFamilyIndices.graphicsFamily, g_vkQueueFamilyIndices.presentFamily };

	float queuePriority = 1.0f;
	for (size_t i = 0; i < COUNT_OF(uniqueQueueFamilies); i++) {
		queueCreateInfos[i].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
		queueCreateInfos[i].queueFamilyIndex = uniqueQueueFamilies[i];
		queueCreateInfos[i].queueCount = 1;
		queueCreateInfos[i].pQueuePriorities = &queuePriority;
	}

	VkPhysicalDeviceFeatures requestedDeviceFeatures;
	memset(&requestedDeviceFeatures,0,sizeof(VkPhysicalDeviceFeatures));

	requestedDeviceFeatures.samplerAnisotropy = VK_TRUE;

	VkDeviceCreateInfo deviceCreateInfo;
	memset(&deviceCreateInfo,0,sizeof(VkDeviceCreateInfo));

	deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	deviceCreateInfo.queueCreateInfoCount = 2;
	deviceCreateInfo.pQueueCreateInfos = queueCreateInfos;
	deviceCreateInfo.pEnabledFeatures = &requestedDeviceFeatures;

	deviceCreateInfo.enabledExtensionCount = COUNT_OF(g_vkNecessaryDeviceExtensions);
	deviceCreateInfo.ppEnabledExtensionNames = g_vkNecessaryDeviceExtensions;

	deviceCreateInfo.enabledLayerCount = 1;
	deviceCreateInfo.ppEnabledLayerNames = g_vkNecessaryLayers;

	vkCreateDevice(g_vkPhysicalDevice, &deviceCreateInfo, g_vkAllocator, &g_vkDevice);

	vkGetDeviceQueue(g_vkDevice, g_vkQueueFamilyIndices.graphicsFamily, 0, &g_vkGraphicsQueue);
	vkGetDeviceQueue(g_vkDevice, g_vkQueueFamilyIndices.presentFamily, 0, &g_vkGraphicsQueue);

}

void VK_ShutdownGraphics(void)
{
	vkDestroyDevice(g_vkDevice, g_vkAllocator);
	vkDestroySurfaceKHR(g_vkInstance, g_vkSurface, NULL);
	VKAPI_loadedfnptr_DestroyDebugUtilsMessengerEXT(g_vkInstance, g_vkDebugMessenger, g_vkAllocator);
	vkDestroyInstance(g_vkInstance, g_vkAllocator);
}

VKAPI_ATTR VkBool32 VKAPI_CALL __VK_DebugCallback(
	VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
	VkDebugUtilsMessageTypeFlagsEXT messageType,
	const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
	void* pUserData)
{
	Printf("VkDbgLayer: %s", pCallbackData->pMessage);

	return VK_FALSE;
}

VkResult VKAPI_loadedfnptr_CreateDebugUtilsMessengerEXT(
	VkInstance instance,
	const VkDebugUtilsMessengerCreateInfoEXT * pCreateInfo,
	const VkAllocationCallbacks * pAllocator,
	VkDebugUtilsMessengerEXT * pDebugMessenger)
{
	PFN_vkCreateDebugUtilsMessengerEXT func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");

	if (func != NULL) {
		return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
	}
	else {
		return VK_ERROR_EXTENSION_NOT_PRESENT;
	}
}

void VKAPI_loadedfnptr_DestroyDebugUtilsMessengerEXT(
	VkInstance instance,
	VkDebugUtilsMessengerEXT debugMessenger,
	const VkAllocationCallbacks* pAllocator)
{
	PFN_vkDestroyDebugUtilsMessengerEXT func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance,"vkDestroyDebugUtilsMessengerEXT");
	if (func != NULL) {
		func(instance, debugMessenger, pAllocator);
	}
}

void VK_InitSwapChain(void)
{
    //
    // Get supported capabilities
    //
    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(g_vkPhysicalDevice, g_vkSurface, &capabilities);

    //
	// Get a list of supported formats
	//
    uint32_t formatCount;
	VkSurfaceFormatKHR *surfFormats;

	vkGetPhysicalDeviceSurfaceFormatsKHR(g_vkPhysicalDevice, g_vkSurface, &formatCount, NULL);
	surfFormats = (VkSurfaceFormatKHR *)malloc(formatCount * sizeof(VkSurfaceFormatKHR));
	vkGetPhysicalDeviceSurfaceFormatsKHR(g_vkPhysicalDevice, g_vkSurface, &formatCount, surfFormats);

    //
    // Choose best swap surface format for swapchain
    //
    
	if (formatCount == 1 && surfFormats[0].format == VK_FORMAT_UNDEFINED) {
        	g_vkFormat = VK_FORMAT_B8G8R8A8_UNORM;
	} else {
		assert(formatCount >= 1);
		g_vkFormat = surfFormats[0].format;
	}
	g_vkColorSpace = surfFormats[0].colorSpace;

    
    //
    // Get present modes
    //
    uint32_t presentModeCount;
    VkPresentModeKHR* presentModes;
	vkGetPhysicalDeviceSurfacePresentModesKHR(g_vkPhysicalDevice, g_vkSurface, &presentModeCount, NULL);

	if (formatCount != 0) {
		presentModes = (VkPresentModeKHR*)malloc(sizeof(VkPresentModeKHR) * presentModeCount);
		vkGetPhysicalDeviceSurfacePresentModesKHR(g_vkPhysicalDevice, g_vkSurface, &presentModeCount, presentModes);
	}
    
    //
    // Choose best present mode
    //
    VkPresentModeKHR bestPresentMode = VK_PRESENT_MODE_FIFO_KHR;

    for (int i = 0; i < presentModeCount; i++) {
        if (presentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
			bestPresentMode = VK_PRESENT_MODE_MAILBOX_KHR; // Prefer triple buffering if its available;
		}
		else if (presentModes[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) {
			bestPresentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;
		}
    }

    //
    // Choose best extent
    //
    VkExtent2D bestExtent;

    if (capabilities.currentExtent.width != (uint32_t)-1) {
		bestExtent = capabilities.currentExtent;
	}
	else {
		VkExtent2D actualExtent;
        memset(&actualExtent,0,sizeof(VkExtent2D));
		SDL_Vulkan_GetDrawableSize(gv_Window,
			(int*)&actualExtent.width, (int*)&actualExtent.height
		);
		actualExtent.width = I_MaxU32(capabilities.minImageExtent.width, I_MinU32(capabilities.maxImageExtent.width, actualExtent.width));
		actualExtent.height = I_MaxU32(capabilities.minImageExtent.height, I_MinU32(capabilities.maxImageExtent.height, actualExtent.height));

		bestExtent = actualExtent;
	}

	// Create semaphores
	VkSemaphoreCreateInfo semaphoreCreateInfo = {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
		.pNext = NULL,
		.flags = 0,
	};


	VkFenceCreateInfo fence_ci = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .pNext = NULL, .flags = VK_FENCE_CREATE_SIGNALED_BIT};
	for (uint32_t i = 0; i < FRAME_LAG; i++) {

		vkCreateFence(g_vkDevice, &fence_ci, NULL, &g_vkFences[i]);
		vkCreateSemaphore(g_vkDevice, &semaphoreCreateInfo, NULL, &g_vkImageAcquiredSemaphores[i]);
		vkCreateSemaphore(g_vkDevice, &semaphoreCreateInfo, NULL, &g_vkDrawCompleteSemaphores[i]);

		if (g_vkSeperateGraphicsPresentQueue) { // probably wont be actually used for a while?
			vkCreateSemaphore(g_vkDevice, &semaphoreCreateInfo, NULL, &g_vkImageOwnershipSemaphores[i]);
		}
	}

	vkGetPhysicalDeviceMemoryProperties(g_vkPhysicalDevice, &g_vkGPUMemoryProperties);

    //
    // The actual part where you create the swapchain
    //
    
	uint32_t imageCount = capabilities.minImageCount + 1;
	if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
		imageCount = capabilities.maxImageCount;
	}
    VkSwapchainCreateInfoKHR swapChainCreateInfo;
    memset(&swapChainCreateInfo,0,sizeof(VkSwapchainCreateInfoKHR));
	swapChainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	swapChainCreateInfo.surface = g_vkSurface;

	swapChainCreateInfo.minImageCount = imageCount;
	swapChainCreateInfo.imageFormat = g_vkFormat;
	swapChainCreateInfo.imageColorSpace = g_vkColorSpace;
	swapChainCreateInfo.imageExtent = bestExtent;
	swapChainCreateInfo.imageArrayLayers = 1; // Are you developing stereoscopic 3D application? No? then keep this to 1
	swapChainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

	uint32_t queueFamilyIndices[] = { g_vkQueueFamilyIndices.graphicsFamily, g_vkQueueFamilyIndices.presentFamily };

	if (g_vkQueueFamilyIndices.graphicsFamily != g_vkQueueFamilyIndices.presentFamily) {
		swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
		swapChainCreateInfo.queueFamilyIndexCount = 2;
		swapChainCreateInfo.pQueueFamilyIndices = queueFamilyIndices;
	}
	else {
		swapChainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
		swapChainCreateInfo.queueFamilyIndexCount = 1;
	}
	swapChainCreateInfo.preTransform = capabilities.currentTransform;
	swapChainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

	swapChainCreateInfo.presentMode = bestPresentMode;
	swapChainCreateInfo.clipped = VK_TRUE;
	swapChainCreateInfo.oldSwapchain = NULL;

	vkCreateSwapchainKHR(g_vkDevice, &swapChainCreateInfo, NULL, &g_vkSwapchain);

	// Swapchain should be created at this point.  Retrieve swapchain images.
	vkGetSwapchainImagesKHR(g_vkDevice, g_vkSwapchain, &g_vkSwapchainImageCount, NULL);
    g_vkSwapchainImages = (VkImage*)malloc(sizeof(VkImage) * g_vkSwapchainImageCount);
	vkGetSwapchainImagesKHR(g_vkDevice, g_vkSwapchain, &g_vkSwapchainImageCount, g_vkSwapchainImages);

	g_vkSwapchainExtent = bestExtent;

}

void VK_ShutdownSwapChain(void)
{
	for (uint32_t i = 0; i < FRAME_LAG; i++) {

		if (g_vkSeperateGraphicsPresentQueue) { // probably wont be actually used for a while?
			vkDestroySemaphore(g_vkDevice, g_vkImageOwnershipSemaphores[i], NULL);
		}
		vkDestroySemaphore(g_vkDevice, g_vkImageAcquiredSemaphores[i], NULL);
		vkDestroySemaphore(g_vkDevice, g_vkDrawCompleteSemaphores[i], NULL);

		vkDestroyFence(g_vkDevice, g_vkFences[i], NULL);

	}
    vkDestroySwapchainKHR(g_vkDevice, g_vkSwapchain, g_vkAllocator);
}

#endif