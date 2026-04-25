//
// Created by nathanial on 1/31/26.
//
module;
#include <algorithm>
#include <fstream>
#include "cstdio"
#include "iostream"
#include "glm/glm.hpp"
#include "stdexcept"
#include "vector"
#include "SDL3/SDL_oldnames.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_timer.h"
#include "vulkan/vulkan.h"
#include "SDL3/SDL_vulkan.h"
export module graphics_init;
import graphics_core;
import graphics_types;
import graphics_font;


namespace GraphicsInit
{
    int screen_w = 1440;
    int screen_h = 720;;


    const float scale = 1.0f;
    const uint16_t MAX_TEXTURES = 30000;

    //external
    export Vec2f GetWindowSize();
    export uint16_t GetMaxTextures();
    export SDL_Window* GetWindowHandle();
    export bool Init_Window(int w = 1440, int h = 720, const char* winName = "program", bool fullscreen = false);

    //internal
    void CreateCommandPool(Graphics::VulkanState& vk);
    Graphics::Queues FindQueues(VkPhysicalDevice gpu, VkSurfaceKHR surface);
    void CreateDevice(Graphics::VulkanState& vk);

    void CreateRenderPass(Graphics::VulkanState& vk);
    void CreateOffscreenRenderPass(Graphics::VulkanState& vk);

    void CreateSwapchain(Graphics::VulkanState& vk);
    void CreateSwapchainImages(Graphics::VulkanState& vk);
    void CreateSwapchainImages(Graphics::VulkanState& vk);

    void CreateDescriptorPool(Graphics::VulkanState& vk);
    void CreateGlobalDescriptorPool(Graphics::VulkanState& vk_state);

    VkShaderModule LoadShaderModule(VkDevice device, const std::string& filename);
    void CreatePipelineLayout(Graphics::VulkanState& vk);
    void CreatePipeline(Graphics::VulkanState& vk);
    void CreateOffscreenPipelineLayout(Graphics::VulkanState& vk);
    void CreateOffscreenPipeline(Graphics::VulkanState& vk);


    void CreateFramebuffers(Graphics::VulkanState& vk);
    static void CreateDescriptorSetLayout(Graphics::VulkanState& vk);
    void AllocateSwapchainCommandBuffers(Graphics::VulkanState& vk);

    static void WaitForDrawableSize(SDL_Window* window);

    //gpus
    void PickPhysicalDevice(Graphics::VulkanState& vk, uint32_t gpu_id = UINT32_MAX);
    void SelectGPU(Graphics::VulkanState& vk, int gpu_id);
    void listGPUs(Graphics::VulkanState& vk);
    void LoadGPUs(Graphics::VulkanState& vk);


    bool Init_Window(int w, int h, const char* winName, bool fullscreen)
    {
        using namespace Graphics;
        VulkanState& vk_state = Get_State();

        if (fullscreen)
        {
            vk_state.window = SDL_CreateWindow(winName, w, h, SDL_WINDOW_VULKAN | SDL_WINDOW_FULLSCREEN);
            WaitForDrawableSize(vk_state.window);
        }
        else
        {
            screen_w = w;
            screen_h = h;
            vk_state.window = SDL_CreateWindow(winName, screen_w, screen_h, SDL_WINDOW_VULKAN);
        }


        if (!vk_state.window) {
            printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
            return false;
        }

        if (!vk_state.window) {
            printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
            return false;
        }

        // 2️⃣ Get Vulkan extensions from SDL
        uint32_t extCount = 0;
        const char* const* sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&extCount);
        if (!sdlExtensions || extCount == 0)
            throw std::runtime_error("SDL failed to provide Vulkan extensions");

        std::vector<const char*> extensions(sdlExtensions, sdlExtensions + extCount);
        extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);

        // ────────────────────────────────────────────────
        // ADD VALIDATION LAYERS
        // ────────────────────────────────────────────────

        // List of desired validation layers (the standard one)
        // std::vector<const char*> validationLayers = {
        //     "VK_LAYER_KHRONOS_validation"
        // };

        // Check which validation layers are actually available
        uint32_t layerCount;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

        std::vector<VkLayerProperties> availableLayers(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

        std::vector<const char*> enabledLayers;

        // for (const char* layerName : validationLayers) {
        //     bool found = false;
        //     for (const auto& layer : availableLayers) {
        //         if (strcmp(layerName, layer.layerName) == 0) {
        //             enabledLayers.push_back(layerName);
        //             found = true;
        //             break;
        //         }
        //     }
        //     if (!found) {
        //         printf("[WARNING] Validation layer '%s' not available - skipping\n", layerName);
        //     }
        // }

        // ────────────────────────────────────────────────

        // 3️⃣ Create Vulkan instance (with validation layers if available)
        VkInstanceCreateInfo instanceInfo{};
        instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        instanceInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        instanceInfo.ppEnabledExtensionNames = extensions.data();

        // Add layers
        instanceInfo.enabledLayerCount = static_cast<uint32_t>(enabledLayers.size());
        instanceInfo.ppEnabledLayerNames = enabledLayers.data();

        if (vkCreateInstance(&instanceInfo, nullptr, &vk_state.instance) != VK_SUCCESS)
            throw std::runtime_error("Failed to create Vulkan instance");

        // Optional: print if validation is active
        if (!enabledLayers.empty()) {
            printf("Vulkan validation layers enabled (%zu)\n", enabledLayers.size());
        } else {
            printf("No validation layers available\n");
        }

        // 4️⃣ Create SDL Vulkan surface
        if (!SDL_Vulkan_CreateSurface(vk_state.window, vk_state.instance, nullptr, &vk_state.surface))
            throw std::runtime_error(std::string("SDL_Vulkan_CreateSurface failed: ") );

        if (vk_state.surface == VK_NULL_HANDLE)
            throw std::runtime_error("Surface is VK_NULL_HANDLE after creation");

        // 5️⃣ Enumerate GPUs
        LoadGPUs(vk_state);
        listGPUs(vk_state);

        // 6️⃣ Pick first GPU with graphics + present support
        PickPhysicalDevice(vk_state);
        CreateDevice(vk_state);

        std::cout << "Selected GPU with graphics queue " << vk_state.graphicsQueueFamily
                  << " and present queue " << vk_state.presentQueueFamily << "\n";

        CreateCommandPool(vk_state);

        // 7️⃣ Swapchain + render pass + framebuffers + command buffers
        CreateSwapchain(vk_state);
        CreateRenderPass(vk_state);
        CreateOffscreenRenderPass(vk_state);
        CreateSwapchainImages(vk_state);
        CreateFramebuffers(vk_state);



        AllocateSwapchainCommandBuffers(vk_state);

        // 8️⃣ Synchronization
        VkSemaphoreCreateInfo semInfo{};
        semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        if (vkCreateSemaphore(vk_state.device, &semInfo, nullptr, &vk_state.imageAvailable) != VK_SUCCESS ||
            vkCreateSemaphore(vk_state.device, &semInfo, nullptr, &vk_state.renderFinished) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create semaphores");
            }

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        if (vkCreateFence(vk_state.device, &fenceInfo, nullptr, &vk_state.inFlight) != VK_SUCCESS)
            throw std::runtime_error("Failed to create fence");

        // 2. Load shader modules
        vk_state.vertexShaderModule   = LoadShaderModule(vk_state.device, "shaders/vert.spv");
        vk_state.fragmentShaderModule = LoadShaderModule(vk_state.device, "shaders/frag.spv");

        // 9️⃣ Pipeline setup
        CreateDescriptorSetLayout(vk_state);
        CreatePipelineLayout(vk_state);
        CreatePipeline(vk_state);
        CreateDescriptorPool(vk_state);

        vk_state.offscreenVertexShaderModule   = LoadShaderModule(vk_state.device, "shaders/offscreen_vert.spv");
        vk_state.offscreenFragmentShaderModule = LoadShaderModule(vk_state.device, "shaders/offscreen_frag.spv");
        CreateOffscreenPipelineLayout(vk_state);
        CreateOffscreenPipeline(vk_state);



        Graphics::CreateSpritesheet("assets/icons/default.jpg");
        vk_state.colors[Colors::White] =        Graphics::CreateSolidColorSpritesheet(255,  255,    255,    255);
        vk_state.colors[Colors::Pink] =         Graphics::CreateSolidColorSpritesheet(255,  192,    203,    255);  // Standard pink
        vk_state.colors[Colors::Red] =          Graphics::CreateSolidColorSpritesheet(255,  0,      0,      255);
        vk_state.colors[Colors::Blue] =         Graphics::CreateSolidColorSpritesheet(0,    0,      255,    255);
        vk_state.colors[Colors::Cyan] =         Graphics::CreateSolidColorSpritesheet(0,    255,    255,    255);    // Full cyan
        vk_state.colors[Colors::DarkGreen] =    Graphics::CreateSolidColorSpritesheet(0,    100,    0,      255); // Dark green
        vk_state.colors[Colors::Green] =        Graphics::CreateSolidColorSpritesheet(0,    255,    0,      255);
        vk_state.colors[Colors::Black] =        Graphics::CreateSolidColorSpritesheet(0,    0,      0,      255);
        vk_state.colors[Colors::Yellow] =       Graphics::CreateSolidColorSpritesheet(255,  255,    0,      255);      // Bright yellow
        vk_state.colors[Colors::Orange] =       Graphics::CreateSolidColorSpritesheet(255,  165,    0,      255);      // Orange
        vk_state.colors[Colors::Purple] =       Graphics::CreateSolidColorSpritesheet(128,  0,      128,    255);      // Purple
        vk_state.colors[Colors::Brown] =        Graphics::CreateSolidColorSpritesheet(165,  42,     42,     255);       // Brown
        vk_state.colors[Colors::Gray] =         Graphics::CreateSolidColorSpritesheet(128,  128,    128,    255);      // Gray
        vk_state.colors[Colors::LightBlue] =    Graphics::CreateSolidColorSpritesheet(173,  216,    230,    255); // Light blue
        vk_state.colors[Colors::LightGreen] =   Graphics::CreateSolidColorSpritesheet(144,  238,    144,    255); // Light green
        vk_state.colors[Colors::Magenta] =      Graphics::CreateSolidColorSpritesheet(255,  0,      255,    255);      // Magenta
        vk_state.colors[Colors::Teal] =         Graphics::CreateSolidColorSpritesheet(0,    128,    128,    255);        // Teal
        vk_state.colors[Colors::Navy] =         Graphics::CreateSolidColorSpritesheet(0,    0,      128,    255);          // Navy blue
        Graphics::Create_Cursor("assets/ui/cursors/cursor_contrast.png");
        Font::InitFontLoader();


        SDL_GetWindowSize(vk_state.window, &screen_w, &screen_h);
        printf("render area2:::  %d %d\n", screen_w, screen_h);
        return true;
    }


    uint16_t GetMaxTextures()
    {
        return MAX_TEXTURES;
    }

    SDL_Window* GetWindowHandle()
    {
        return Graphics::Get_State().window;
    }

    Vec2f GetWindowSize()
    {
        return {(float)screen_w, (float)screen_h};
    }



    static void WaitForDrawableSize(SDL_Window* window)
    {
        SDL_Event e;
        if (SDL_SyncWindow(window))

            for (;;)
            {
                SDL_WaitEvent(&e);

                if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED &&
                    e.window.windowID == SDL_GetWindowID(window))
                {
                    SDL_GetWindowSizeInPixels(window, &screen_w, &screen_w);
                    printf("Drawable pixel size %dpx %dpx\n", screen_w, screen_h);
                    return;
                }
            }
    }


    void AllocateSwapchainCommandBuffers(Graphics::VulkanState& vk)
    {
        // Free old ones if they exist
        if (!vk.commandBuffers.empty()) {
            vkFreeCommandBuffers(
                vk.device,
                vk.commandPool,
                static_cast<uint32_t>(vk.commandBuffers.size()),
                vk.commandBuffers.data()
            );
        }

        vk.commandBuffers.resize(vk.framebuffers.size());

        VkCommandBufferAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        alloc.commandPool = vk.commandPool;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc.commandBufferCount =
            static_cast<uint32_t>(vk.commandBuffers.size());

        vkAllocateCommandBuffers(
            vk.device,
            &alloc,
            vk.commandBuffers.data()
        );
    }


    void LoadGPUs(Graphics::VulkanState& vk)
    {
        vk.gpus.clear();

        uint32_t gpuCount = 0;
        vkEnumeratePhysicalDevices(vk.instance, &gpuCount, nullptr);
        if (gpuCount == 0) {
            throw std::runtime_error("No Vulkan-compatible GPUs found!");
        }

        //prep vector
        vk.gpus.resize(gpuCount);
        vkEnumeratePhysicalDevices(vk.instance, &gpuCount, vk.gpus.data());
    }



    void SelectGPU(Graphics::VulkanState& vk, int gpu_id) {
        vk.physicalDevice = vk.gpus[gpu_id];

        // Query queue families
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(vk.physicalDevice, &queueFamilyCount, nullptr);
        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(vk.physicalDevice, &queueFamilyCount, queueFamilies.data());

        int graphicsFamily = -1;
        int presentFamily = -1;

        for (uint32_t i = 0; i < queueFamilies.size(); i++) {
            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(vk.physicalDevice, i, vk.surface, &presentSupport);

            if ((queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && graphicsFamily == -1)
                graphicsFamily = i;

            if (presentSupport && presentFamily == -1)
                presentFamily = i;

            if (graphicsFamily != -1 && presentFamily != -1)
                break;
        }

        if (graphicsFamily == -1 || presentFamily == -1)
            throw std::runtime_error("Failed to find suitable queue families");

        float queuePriority = 1.0f;
        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;

        // Graphics queue
        VkDeviceQueueCreateInfo graphicsQueueInfo{};
        graphicsQueueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        graphicsQueueInfo.queueFamilyIndex = graphicsFamily;
        graphicsQueueInfo.queueCount = 1;
        graphicsQueueInfo.pQueuePriorities = &queuePriority;
        queueCreateInfos.push_back(graphicsQueueInfo);

        // Separate present queue if different
        if (presentFamily != graphicsFamily) {
            VkDeviceQueueCreateInfo presentQueueInfo{};
            presentQueueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            presentQueueInfo.queueFamilyIndex = presentFamily;
            presentQueueInfo.queueCount = 1;
            presentQueueInfo.pQueuePriorities = &queuePriority;
            queueCreateInfos.push_back(presentQueueInfo);
        }

        // Enable swapchain extension
        const char* deviceExtensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

        VkDeviceCreateInfo deviceInfo{};
        deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
        deviceInfo.pQueueCreateInfos = queueCreateInfos.data();
        deviceInfo.enabledExtensionCount = 1;
        deviceInfo.ppEnabledExtensionNames = deviceExtensions;

        if (vkCreateDevice(vk.physicalDevice, &deviceInfo, nullptr, &vk.device) != VK_SUCCESS)
            throw std::runtime_error("Failed to create logical device");

        // Retrieve queues
        vkGetDeviceQueue(vk.device, graphicsFamily, 0, &vk.graphicsQueue);
        vkGetDeviceQueue(vk.device, presentFamily, 0, &vk.presentQueue);
    }

    void listGPUs(Graphics::VulkanState& vk) {
        //iterate vector
        std::cout << "Available Vulkan GPUs:\n";
        for (uint32_t i = 0; i < vk.gpus.size(); ++i) {
            VkPhysicalDeviceProperties props;
            vkGetPhysicalDeviceProperties(vk.gpus[i], &props);


            std::cout << i << ": " << props.deviceName
            << " | Vulkan API: "
            << VK_VERSION_MAJOR(props.apiVersion) << "."
            << VK_VERSION_MINOR(props.apiVersion) << "."
            << VK_VERSION_PATCH(props.apiVersion)
            << "\n";
        }
    }

    // 1️⃣ Select GPU + queues (fully defined)

    Graphics::Queues FindQueues(VkPhysicalDevice gpu, VkSurfaceKHR surface) {
        Graphics::Queues q{};
        q.graphics = UINT32_MAX;
        q.present  = UINT32_MAX;

        uint32_t count = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);
        if (count == 0)
            throw std::runtime_error("GPU has no queue families!");

        std::vector<VkQueueFamilyProperties> props(count);
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, props.data());

        for (uint32_t i = 0; i < count; i++) {
            VkBool32 presentSupported = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(gpu, i, surface, &presentSupported);

            // First graphics queue
            if ((props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && q.graphics == UINT32_MAX)
                q.graphics = i;

            // First present queue
            if (presentSupported && q.present == UINT32_MAX)
                q.present = i;

            if (q.graphics != UINT32_MAX && q.present != UINT32_MAX)
                break; // found both queues
        }

        if (q.graphics == UINT32_MAX || q.present == UINT32_MAX)
            throw std::runtime_error("Failed to find suitable graphics + present queues");

        return q;
    }

    // 2️⃣ Pick the physical device
    void PickPhysicalDevice(Graphics::VulkanState& vk, uint32_t gpu_id) {
        uint32_t gpuCount = 0;
        vkEnumeratePhysicalDevices(vk.instance, &gpuCount, nullptr);
        if (gpuCount == 0)
            throw std::runtime_error("No Vulkan-compatible GPUs found!");

        std::vector<VkPhysicalDevice> devices(gpuCount);
        vkEnumeratePhysicalDevices(vk.instance, &gpuCount, devices.data());

        int i = 0;
        for (auto gpu : devices) {
            if (gpu_id != UINT32_MAX && i != gpu_id)
            {
                i++;
                continue;
            }

            VkPhysicalDeviceProperties props;
            vkGetPhysicalDeviceProperties(gpu, &props);
            std::cout << "Selected gpu" << gpu_id << ": " << props.deviceName
            << " | Vulkan API: "
            << VK_VERSION_MAJOR(props.apiVersion) << "."
            << VK_VERSION_MINOR(props.apiVersion) << "."
            << VK_VERSION_PATCH(props.apiVersion)
            << "\n";

            try {
                Graphics::Queues q = FindQueues(gpu, vk.surface);
                vk.physicalDevice = gpu;
                vk.graphicsQueueFamily = q.graphics;
                vk.presentQueueFamily  = q.present;
                return;
            } catch (...) {
                std::cout << "FALIED !!!! Selected gpu" << gpu_id << ": " << props.deviceName
                 << " | Vulkan API: "
                 << VK_VERSION_MAJOR(props.apiVersion) << "."
                 << VK_VERSION_MINOR(props.apiVersion) << "."
                 << VK_VERSION_PATCH(props.apiVersion)
                 << "\n";
                continue;
            }
        }

        throw std::runtime_error("No suitable GPU found with graphics + present support");
    }

    //STEP 2 — Create logical device
    void CreateDevice(Graphics::VulkanState& vk) {
        if (vk.physicalDevice == VK_NULL_HANDLE)
            throw std::runtime_error("Physical device not selected!");

        float priority = 1.0f;
        std::vector<VkDeviceQueueCreateInfo> queueInfos;

        // Graphics queue
        VkDeviceQueueCreateInfo graphicsInfo{};
        graphicsInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        graphicsInfo.queueFamilyIndex = vk.graphicsQueueFamily;
        graphicsInfo.queueCount = 1;
        graphicsInfo.pQueuePriorities = &priority;
        queueInfos.push_back(graphicsInfo);

        // Present queue (if different)
        if (vk.presentQueueFamily != vk.graphicsQueueFamily) {
            VkDeviceQueueCreateInfo presentInfo{};
            presentInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            presentInfo.queueFamilyIndex = vk.presentQueueFamily;
            presentInfo.queueCount = 1;
            presentInfo.pQueuePriorities = &priority;
            queueInfos.push_back(presentInfo);
        }

        const char* extensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

        VkDeviceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueInfos.size());
        createInfo.pQueueCreateInfos = queueInfos.data();
        createInfo.enabledExtensionCount = 1;
        createInfo.ppEnabledExtensionNames = extensions;

        VkResult r = vkCreateDevice(vk.physicalDevice, &createInfo, nullptr, &vk.device);
        if (r != VK_SUCCESS)
            throw std::runtime_error("Failed to create logical device");

        // Retrieve queues
        vkGetDeviceQueue(vk.device, vk.graphicsQueueFamily, 0, &vk.graphicsQueue);
        vkGetDeviceQueue(vk.device, vk.presentQueueFamily, 0, &vk.presentQueue);

        if (vk.graphicsQueue == VK_NULL_HANDLE)
            throw std::runtime_error("Failed to get graphics queue");
        if (vk.presentQueue == VK_NULL_HANDLE)
            throw std::runtime_error("Failed to get present queue");
    }





    // 4️⃣ Swapchain (now swapchain / swapFormat exist)

void CreateSwapchain(Graphics::VulkanState& vk) {
    // 1. Get surface capabilities
    VkSurfaceCapabilitiesKHR caps{};
    VkResult res = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        vk.physicalDevice,
        vk.surface,
        &caps
    );
    if (res != VK_SUCCESS) {
        throw std::runtime_error("vkGetPhysicalDeviceSurfaceCapabilitiesKHR failed: " + std::to_string(res));
    }

    // 2. Choose swap extent (use currentExtent if valid, otherwise clamp to min/max)
    if (caps.currentExtent.width != UINT32_MAX) {
        vk.swapExtent = caps.currentExtent;
    } else {
        // If currentExtent is invalid (some platforms), clamp to a reasonable size
        vk.swapExtent.width  = std::clamp((uint32_t)screen_w, caps.minImageExtent.width,  caps.maxImageExtent.width);
        vk.swapExtent.height = std::clamp((uint32_t)screen_h, caps.minImageExtent.height, caps.maxImageExtent.height);
    }

    // 3. Query available surface formats
    uint32_t formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physicalDevice, vk.surface, &formatCount, nullptr);

    if (formatCount == 0) {
        throw std::runtime_error("No surface formats available!");
    }

    std::vector<VkSurfaceFormatKHR> availableFormats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(vk.physicalDevice, vk.surface, &formatCount, availableFormats.data());

    // 4. Choose preferred format: B8G8R8A8_SRGB is most common/supported
    VkSurfaceFormatKHR chosenFormat = availableFormats[0];  // fallback

    for (const auto& fmt : availableFormats) {
        if (fmt.format == VK_FORMAT_B8G8R8A8_SRGB &&
            fmt.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosenFormat = fmt;
            break;
        }
    }

    // Optional: if you really want RGBA order and it's available
    // for (const auto& fmt : availableFormats) {
    //     if (fmt.format == VK_FORMAT_R8G8B8A8_SRGB && fmt.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
    //         chosenFormat = fmt;
    //         break;
    //     }
    // }

    vk.swapFormat     = chosenFormat.format;
    vk.swapColorSpace = chosenFormat.colorSpace;

    // Debug print (remove later if you want)
    printf("Chosen swapchain format: 0x%X (%s), color space: 0x%X\n",
           vk.swapFormat,
           (vk.swapFormat == VK_FORMAT_B8G8R8A8_SRGB) ? "B8G8R8A8_SRGB" :
           (vk.swapFormat == VK_FORMAT_R8G8B8A8_SRGB) ? "R8G8B8A8_SRGB" : "Other",
           vk.swapColorSpace);

    // 5. Image count (triple buffering preferred, but respect limits)
    uint32_t imageCount = caps.minImageCount + 1;  // aim for triple buffering
    if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount) {
        imageCount = caps.maxImageCount;
    }

    // 6. Choose present mode (prefer mailbox for lower latency if available)
    uint32_t presentModeCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(vk.physicalDevice, vk.surface, &presentModeCount, nullptr);

    std::vector<VkPresentModeKHR> presentModes(presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(vk.physicalDevice, vk.surface, &presentModeCount, presentModes.data());

    VkPresentModeKHR chosenPresentMode = VK_PRESENT_MODE_FIFO_KHR;  // safe default (vsync)

    for (const auto& mode : presentModes) {
        if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
            chosenPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;  // lowest latency, good for games
            break;
        }
        if (mode == VK_PRESENT_MODE_IMMEDIATE_KHR) {
            chosenPresentMode = VK_PRESENT_MODE_IMMEDIATE_KHR;  // no vsync, tearing possible
            // You can prefer this if you want max FPS and don't mind tearing
        }
    }

    // 7. Create the swapchain
    VkSwapchainCreateInfoKHR info{};
    info.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface          = vk.surface;
    info.minImageCount    = imageCount;
    info.imageFormat      = vk.swapFormat;
    info.imageColorSpace  = vk.swapColorSpace;
    info.imageExtent      = vk.swapExtent;
    info.imageArrayLayers = 1;
    info.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.preTransform     = caps.currentTransform;
    info.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode      = chosenPresentMode;
    info.clipped          = VK_TRUE;
    info.oldSwapchain     = VK_NULL_HANDLE;  // for resize/recreation later

    // Queue family sharing
    uint32_t queueFamilyIndices[] = { vk.graphicsQueueFamily, vk.presentQueueFamily };
    if (vk.graphicsQueueFamily != vk.presentQueueFamily) {
        info.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = 2;
        info.pQueueFamilyIndices   = queueFamilyIndices;
    } else {
        info.imageSharingMode      = VK_SHARING_MODE_EXCLUSIVE;
        info.queueFamilyIndexCount = 0;
        info.pQueueFamilyIndices   = nullptr;
    }

    res = vkCreateSwapchainKHR(vk.device, &info, nullptr, &vk.swapchain);
    if (res != VK_SUCCESS) {
        throw std::runtime_error("vkCreateSwapchainKHR failed: " + std::to_string(res));
    }

    printf("Swapchain created successfully: %u images, %dx%d, format 0x%X, present mode %d\n",
           imageCount, vk.swapExtent.width, vk.swapExtent.height,
           vk.swapFormat, chosenPresentMode);
}

    // 5️⃣ Render pass (now renderPass exists)

    void CreateRenderPass(Graphics::VulkanState& vk) {
        VkAttachmentDescription color{};
        color.format = vk.swapFormat;
        color.samples = VK_SAMPLE_COUNT_1_BIT;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        VkAttachmentReference ref{};
        ref.attachment = 0;
        ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkSubpassDescription sub{};
        sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sub.colorAttachmentCount = 1;
        sub.pColorAttachments = &ref;

        VkRenderPassCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        info.attachmentCount = 1;
        info.pAttachments = &color;
        info.subpassCount = 1;
        info.pSubpasses = &sub;

        vkCreateRenderPass(vk.device, &info, nullptr, &vk.renderPass);
    }

    void CreateOffscreenRenderPass(Graphics::VulkanState& vk)
    {
        VkAttachmentDescription color{};
        color.format         = vk.swapFormat;
        color.samples        = VK_SAMPLE_COUNT_1_BIT;
        color.loadOp         = VK_ATTACHMENT_LOAD_OP_CLEAR;     // ← this
        color.storeOp        = VK_ATTACHMENT_STORE_OP_STORE;
        color.stencilLoadOp  = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        color.initialLayout  = VK_IMAGE_LAYOUT_UNDEFINED;
        color.finalLayout    = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkAttachmentReference ref{};
        ref.attachment = 0;
        ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &ref;

        VkSubpassDependency dependency{};
        dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
        dependency.dstSubpass = 0;
        dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependency.dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        dependency.srcAccessMask = 0;
        dependency.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        dependency.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

        VkRenderPassCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        info.attachmentCount = 1;
        info.pAttachments = &color;
        info.subpassCount = 1;
        info.pSubpasses = &subpass;
        info.dependencyCount = 1;                // ← add this
        info.pDependencies = &dependency;        // ← add this

        vkCreateRenderPass(
            vk.device,
            &info,
            nullptr,
            &vk.offscreenRenderPass
        );
    }



    // 6️⃣ Command buffer (cmd is now defined)

    void CreateCommandPool(Graphics::VulkanState& vk)
    {
        VkCommandPoolCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        info.queueFamilyIndex = vk.graphicsQueueFamily;
        info.flags =
            VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

        vkCreateCommandPool(
            vk.device,
            &info,
            nullptr,
            &vk.commandPool
        );
    }




    void CreateSwapchainImages(Graphics::VulkanState& vk) {
        uint32_t count = 0;
        vkGetSwapchainImagesKHR(vk.device, vk.swapchain, &count, nullptr);

        vk.swapImages.resize(count);
        vkGetSwapchainImagesKHR(vk.device, vk.swapchain, &count, vk.swapImages.data());

        vk.swapImageViews.resize(count);

        for (uint32_t i = 0; i < count; i++) {
            VkImageViewCreateInfo view{};
            view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            view.image = vk.swapImages[i];
            view.viewType = VK_IMAGE_VIEW_TYPE_2D;
            view.format = vk.swapFormat;
            view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            view.subresourceRange.levelCount = 1;
            view.subresourceRange.layerCount = 1;

            vkCreateImageView(vk.device, &view, nullptr, &vk.swapImageViews[i]);
        }
    }


    VkShaderModule LoadShaderModule(VkDevice device, const std::string& filename) {
        // Read SPIR-V binary
        std::ifstream file(filename, std::ios::ate | std::ios::binary);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open shader file: " + filename);
        }

        size_t fileSize = (size_t)file.tellg();
        std::vector<char> buffer(fileSize);

        file.seekg(0);
        file.read(buffer.data(), fileSize);
        file.close();

        // Create VkShaderModule
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = buffer.size();
        createInfo.pCode = reinterpret_cast<const uint32_t*>(buffer.data());

        VkShaderModule shaderModule;
        if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create shader module for: " + filename);
        }

        return shaderModule;
    }


    void CreateOffscreenPipelineLayout(Graphics::VulkanState& vk)
    {
        VkPipeline offscreenPipeline = VK_NULL_HANDLE;

        // Reuse most of your existing pipeline creation code, but adjust:

        // Optional: different push constant range if needed
        VkPushConstantRange offscreenPushRange{};
        offscreenPushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        offscreenPushRange.offset     = 0;
        offscreenPushRange.size       = sizeof(Graphics::PushConstants2D);  // same for now

        // Descriptor set layout for texture
        VkDescriptorSetLayoutBinding texBinding{};
        texBinding.binding = 0;
        texBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        texBinding.descriptorCount = 1;
        texBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &texBinding;

        if (vkCreateDescriptorSetLayout(vk.device, &layoutInfo, nullptr, &vk.descriptorSetLayout) != VK_SUCCESS)
            throw std::runtime_error("Failed to create descriptor set layout");


        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = 1;
        pipelineLayoutInfo.pSetLayouts    = &vk.descriptorSetLayout;
        pipelineLayoutInfo.pushConstantRangeCount = 1;
        pipelineLayoutInfo.pPushConstantRanges    = &offscreenPushRange;

        vkCreatePipelineLayout(vk.device, &pipelineLayoutInfo, nullptr, &vk.offscreenPipelineLayout);
    }


    void CreatePipelineLayout(Graphics::VulkanState& vk) {
        // Push constant range
        VkPushConstantRange pushConstant{};
        pushConstant.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        pushConstant.offset = 0;
        pushConstant.size = sizeof(Graphics::PushConstants2D);

        // Descriptor set layout for texture
        VkDescriptorSetLayoutBinding texBinding{};
        texBinding.binding = 0;
        texBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        texBinding.descriptorCount = 1;
        texBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &texBinding;

        if (vkCreateDescriptorSetLayout(vk.device, &layoutInfo, nullptr, &vk.descriptorSetLayout) != VK_SUCCESS)
            throw std::runtime_error("Failed to create descriptor set layout");

        // Pipeline layout
        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = 1;
        pipelineLayoutInfo.pSetLayouts = &vk.descriptorSetLayout;
        pipelineLayoutInfo.pushConstantRangeCount = 1;
        pipelineLayoutInfo.pPushConstantRanges = &pushConstant;

        if (vkCreatePipelineLayout(vk.device, &pipelineLayoutInfo, nullptr, &vk.pipelineLayout) != VK_SUCCESS)
            throw std::runtime_error("Failed to create pipeline layout");
    }



    VkShaderModule CreateShaderModule(VkDevice device, const std::vector<char>& code) {
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = code.size();
        createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

        VkShaderModule shaderModule;
        if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS)
            throw std::runtime_error("Failed to create shader module");
        return shaderModule;
    }


    void CreateOffscreenPipeline(Graphics::VulkanState& vk)
    {
        VkPipelineShaderStageCreateInfo vertStage{};
        vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertStage.module = vk.offscreenVertexShaderModule;
        vertStage.pName = "main";

        VkPipelineShaderStageCreateInfo fragStage{};
        fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragStage.module = vk.offscreenFragmentShaderModule;
        fragStage.pName = "main";

        VkPipelineShaderStageCreateInfo stages[] = {vertStage, fragStage};

        // Vertex input: vec2 position
        VkVertexInputBindingDescription bindingDesc{};
        bindingDesc.binding = 0;
        bindingDesc.stride = sizeof(glm::vec2);
        bindingDesc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attrDesc{};
        attrDesc.binding = 0;
        attrDesc.location = 0;
        attrDesc.format = VK_FORMAT_R32G32_SFLOAT;
        attrDesc.offset = 0;

        // VkPipelineVertexInputStateCreateInfo vertexInput{};
        // vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        // vertexInput.vertexBindingDescriptionCount = 1;
        // vertexInput.pVertexBindingDescriptions = &bindingDesc;
        // vertexInput.vertexAttributeDescriptionCount = 1;
        // vertexInput.pVertexAttributeDescriptions = &attrDesc;

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount = 0;  // ← change to 0
        vertexInput.vertexAttributeDescriptionCount = 0;  // ← change to 0
        vertexInput.pVertexBindingDescriptions = nullptr;
        vertexInput.pVertexAttributeDescriptions = nullptr;


        // Input assembly
        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssembly.primitiveRestartEnable = VK_FALSE;

        // Viewport & scissor dynamic
        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        // Rasterizer
        VkPipelineRasterizationStateCreateInfo raster{};
        raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        raster.polygonMode = VK_POLYGON_MODE_FILL;
        raster.cullMode = VK_CULL_MODE_NONE;
        raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        raster.lineWidth = 1.0f;

        // Multisampling
        VkPipelineMultisampleStateCreateInfo multisample{};
        multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        // Color blending
        VkPipelineColorBlendAttachmentState colorBlend{};
        colorBlend.blendEnable         = VK_TRUE;
        colorBlend.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlend.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO;
        colorBlend.colorBlendOp        = VK_BLEND_OP_ADD;
        colorBlend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;          // or VK_BLEND_FACTOR_ZERO if you want to overwrite alpha
        colorBlend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        colorBlend.alphaBlendOp        = VK_BLEND_OP_ADD;
        colorBlend.colorWriteMask      = VK_COLOR_COMPONENT_R_BIT |
                                                   VK_COLOR_COMPONENT_G_BIT |
                                                   VK_COLOR_COMPONENT_B_BIT |
                                                   VK_COLOR_COMPONENT_A_BIT;

        VkPipelineColorBlendStateCreateInfo colorBlendState{};
        colorBlendState.pAttachments        = &colorBlend;
        colorBlendState.attachmentCount     = 1;
        colorBlendState.logicOpEnable       = VK_FALSE;
        colorBlendState.logicOp             = VK_LOGIC_OP_COPY;
        colorBlendState.blendConstants[0]   = 0.0f;   // etc.


        // Dynamic states
        VkDynamicState dynStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynState{};
        dynState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynState.dynamicStateCount = 2;
        dynState.pDynamicStates = dynStates;

        // Pipeline create
        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &raster;
        pipelineInfo.pMultisampleState = &multisample;
        pipelineInfo.pColorBlendState = &colorBlendState;
        pipelineInfo.pDynamicState = &dynState;
        pipelineInfo.layout = vk.offscreenPipelineLayout;
        pipelineInfo.renderPass = vk.offscreenRenderPass;
        pipelineInfo.subpass = 0;

        if (vkCreateGraphicsPipelines(vk.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &vk.offscreenPipeline) != VK_SUCCESS)
            throw std::runtime_error("Failed to create graphics pipeline");
    }


    void CreatePipeline(Graphics::VulkanState& vk) {
    // Shader stages
        VkPipelineShaderStageCreateInfo vertStage{};
        vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertStage.module = vk.vertexShaderModule;
        vertStage.pName = "main";

        VkPipelineShaderStageCreateInfo fragStage{};
        fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragStage.module = vk.fragmentShaderModule;
        fragStage.pName = "main";

        VkPipelineShaderStageCreateInfo stages[] = {vertStage, fragStage};

        // Vertex input: vec2 position
        VkVertexInputBindingDescription bindingDesc{};
        bindingDesc.binding = 0;
        bindingDesc.stride = sizeof(glm::vec2);
        bindingDesc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attrDesc{};
        attrDesc.binding = 0;
        attrDesc.location = 0;
        attrDesc.format = VK_FORMAT_R32G32_SFLOAT;
        attrDesc.offset = 0;

        // VkPipelineVertexInputStateCreateInfo vertexInput{};
        // vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        // vertexInput.vertexBindingDescriptionCount = 1;
        // vertexInput.pVertexBindingDescriptions = &bindingDesc;
        // vertexInput.vertexAttributeDescriptionCount = 1;
        // vertexInput.pVertexAttributeDescriptions = &attrDesc;

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount = 0;  // ← change to 0
        vertexInput.vertexAttributeDescriptionCount = 0;  // ← change to 0
        vertexInput.pVertexBindingDescriptions = nullptr;
        vertexInput.pVertexAttributeDescriptions = nullptr;


        // Input assembly
        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssembly.primitiveRestartEnable = VK_FALSE;

        // Viewport & scissor dynamic
        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        // Rasterizer
        VkPipelineRasterizationStateCreateInfo raster{};
        raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        raster.polygonMode = VK_POLYGON_MODE_FILL;
        raster.cullMode = VK_CULL_MODE_NONE;
        raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        raster.lineWidth = 1.0f;

        // Multisampling
        VkPipelineMultisampleStateCreateInfo multisample{};
        multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        // Color blending
        VkPipelineColorBlendAttachmentState colorBlend{};
        colorBlend.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        colorBlend.blendEnable = VK_TRUE;
        colorBlend.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        colorBlend.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colorBlend.colorBlendOp = VK_BLEND_OP_ADD;
        colorBlend.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        colorBlend.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        colorBlend.alphaBlendOp = VK_BLEND_OP_ADD;

        VkPipelineColorBlendStateCreateInfo colorBlendState{};
        colorBlendState.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlendState.attachmentCount = 1;
        colorBlendState.pAttachments = &colorBlend;

        // Dynamic states
        VkDynamicState dynStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynState{};
        dynState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynState.dynamicStateCount = 2;
        dynState.pDynamicStates = dynStates;

        // Pipeline create
        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &raster;
        pipelineInfo.pMultisampleState = &multisample;
        pipelineInfo.pColorBlendState = &colorBlendState;
        pipelineInfo.pDynamicState = &dynState;
        pipelineInfo.layout = vk.pipelineLayout;
        pipelineInfo.renderPass = vk.renderPass;
        pipelineInfo.subpass = 0;

        if (vkCreateGraphicsPipelines(vk.device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &vk.pipeline) != VK_SUCCESS)
            throw std::runtime_error("Failed to create graphics pipeline");
    }



    void CreateDescriptorPool(Graphics::VulkanState& vk) {
        VkDescriptorPoolSize poolSize{};
        poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSize.descriptorCount = MAX_TEXTURES; // adjust depending on how many textures you plan to load

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;
        poolInfo.maxSets = MAX_TEXTURES; // total descriptor sets

        if (vkCreateDescriptorPool(vk.device, &poolInfo, nullptr, &vk.descriptorPool) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create descriptor pool!");
        }
    }


    void CreateFramebuffers(Graphics::VulkanState& vk) {
        vk.framebuffers.resize(vk.swapImageViews.size());

        for (size_t i = 0; i < vk.swapImageViews.size(); i++) {
            VkImageView views[] = { vk.swapImageViews[i] };

            VkFramebufferCreateInfo fb{};
            fb.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            fb.renderPass = vk.renderPass;
            fb.attachmentCount = 1;
            fb.pAttachments = views;
            fb.width = vk.swapExtent.width;
            fb.height = vk.swapExtent.height;
            fb.layers = 1;

            vkCreateFramebuffer(vk.device, &fb, nullptr, &vk.framebuffers[i]);
        }
    }




    static void CreateDescriptorSetLayout(Graphics::VulkanState& vk)
    {
        if (vk.descriptorSetLayout != VK_NULL_HANDLE) return; // already created

        VkDescriptorSetLayoutBinding layoutBinding{};
        layoutBinding.binding = 0;
        layoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        layoutBinding.descriptorCount = 1;
        layoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        layoutBinding.pImmutableSamplers = nullptr;

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &layoutBinding;

        if (vkCreateDescriptorSetLayout(vk.device, &layoutInfo, nullptr, &vk.descriptorSetLayout) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create descriptor set layout");
        }
    }


    void CreateGlobalDescriptorPool(Graphics::VulkanState& vk)
    {
        VkDescriptorPoolSize poolSize{};
        poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSize.descriptorCount = MAX_TEXTURES;

        VkDescriptorPoolCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        info.flags = 0; // set VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT only if you plan to free sets individually
        info.poolSizeCount = 1;
        info.pPoolSizes = &poolSize;
        info.maxSets = MAX_TEXTURES;

        if (vkCreateDescriptorPool(vk.device, &info, nullptr, &vk.descriptorPool) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create global descriptor pool");
        }
    }


}