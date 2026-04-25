
// Created by nathanial on 1/30/26.

//
module;
#include <cstdio>
#include <stdexcept>
#include <vector>
#include <iostream>
#define STB_IMAGE_IMPLEMENTATION
#include <algorithm>
#include <unordered_map>
#include "cstring";
#include "../libs/stb_image.h"
#include "atomic";
#include "vulkan/vulkan.h";
#include "SDL3/SDL_vulkan.h";
#include "SDL3/SDL.h"
#include "glm/glm.hpp";
export module graphics_core;
import graphics_types;


namespace Graphics
{
    bool DEBUG = false;

    export struct RectPx {
        float x = 0.0f;
        float y = 0.0f;
        float w = 100.0f;
        float h = 100.0f;

        RectPx& operator=(const Rectf& other)
        {
            x = other.pos.x;
            y = other.pos.y;
            w = other.w;
            h = other.h;
            return *this;
        }
    };

    export struct Vec4f {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float w = 0.0f;
    };

    export struct PushConstants2D {
        float rectPx[4];   // x, y, w, h   (pixels, top-left origin)
        float uv[4];       // u0, v0, u1, v1 (normalized 0..1)
        float screenPx[2]; // screenW, screenH
        float _pad0[2];
        float color[4];    // r, g, b, a   ← ADD THIS (4 floats = 16 bytes)
    };


    export struct Vertex {
        glm::vec2 pos;
        glm::vec2 uv;
    };


    export struct Queues {
        uint32_t graphics = UINT32_MAX;
        uint32_t present  = UINT32_MAX;
    };


    struct Spritesheet {
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        VkSampler sampler = VK_NULL_HANDLE;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;

        uint32_t width = 0;
        uint32_t height = 0;
    };


    struct RenderTarget
    {
        VkImage image = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkImageView view = VK_NULL_HANDLE;
        VkFramebuffer framebuffer = VK_NULL_HANDLE;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;

        uint32_t width = 0;
        uint32_t height = 0;


        std::vector<uint32_t> spriteIndices; // sprites that belong to this RT
        bool dirty = true;   // <-- NEW
    };


    enum class SpriteTarget : uint8_t
    {
        Screen,
        Offscreen
    };


    struct Sprite {
        uint32_t sheetIndex;
        RectPx rectPx;
        glm::vec4 uv;
        Color color = {255, 255, 255, 255};

        SpriteLayer layer = SpriteLayer::Background;     // major ordering
        uint16_t order = 0;                             // fine ordering

        SpriteTarget target = SpriteTarget::Screen;
        VkDescriptorSet descriptorSet = VK_NULL_HANDLE;

        bool alive = true;
    };


    export struct VulkanState {
        SDL_Window *window = nullptr;
        std::vector<VkPhysicalDevice> gpus;


        VkInstance instance = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkDevice device = VK_NULL_HANDLE;
        VkSurfaceKHR surface = VK_NULL_HANDLE;

        VkQueue graphicsQueue = VK_NULL_HANDLE;
        VkQueue presentQueue  = VK_NULL_HANDLE;

        uint32_t graphicsQueueFamily = UINT32_MAX;
        uint32_t presentQueueFamily  = UINT32_MAX;

        VkSwapchainKHR swapchain = VK_NULL_HANDLE;
        VkExtent2D swapExtent{};

        VkFormat swapFormat{};
        VkColorSpaceKHR swapColorSpace{};

        std::vector<VkImage> swapImages;
        std::vector<VkImageView> swapImageViews;
        std::vector<VkFramebuffer> framebuffers;



        VkCommandPool commandPool = VK_NULL_HANDLE;
        std::vector<VkCommandBuffer> commandBuffers;

        VkSemaphore imageAvailable;
        VkSemaphore renderFinished;
        VkFence inFlight;
        VkCommandBuffer commandBuffer;




        VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
        VkPipeline pipeline = VK_NULL_HANDLE;
        VkShaderModule vertexShaderModule;
        VkShaderModule fragmentShaderModule;
        VkRenderPass renderPass = VK_NULL_HANDLE;



        VkPipelineLayout offscreenPipelineLayout = VK_NULL_HANDLE;
        VkPipeline offscreenPipeline = VK_NULL_HANDLE;
        VkShaderModule offscreenVertexShaderModule;
        VkShaderModule offscreenFragmentShaderModule;
        VkRenderPass offscreenRenderPass;


        // --- NEW: vertex buffer for quad ---
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory vertexBufferMemory = VK_NULL_HANDLE;
        uint32_t vertexCount = 0;

        // --- textures (N) ---
        std::unordered_map<std::string, uint32_t> spritesheet_map;
        std::vector<Spritesheet> spritesheets;
        std::vector<Sprite> sprites;

        std::vector<uint32_t> gSpriteDrawOrder;
        std::vector<uint32_t> gFreeSpriteSlots;


        std::vector<bool> spriteVisible;
        std::vector<bool> spritesheetVisible;

        EnumGrowVector<uint8_t, Colors> colors;
        std::vector<RenderTarget> renderTargets;

        // Descriptor set plumbing shared by all textures
        VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
        VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    };

    VulkanState vk_state;

    export VulkanState& Get_State()
    {
        return vk_state;
    }

    static std::atomic<bool> gNeedsRedraw{true};
    static std::atomic<bool> gSortDirty{false};


    static std::vector<Vertex> gQuadVertices;
    Queues queues;

    ////////////////////
    //  CORE
    //?///////////////////////

    //user
    export uint32_t CreateSpritesheet(const char* path);
    export uint32_t CreateSpritesheet(const std::string &path);

    // export uint32_t CreateSprite(uint32_t sheetIndex, const RectPx &screenRect, SpriteLayer layer = SpriteLayer::Background, uint16_t order = 0, const glm::vec4 &uv = {0,0,1,1});
    export uint32_t CreateSprite(uint32_t sheetIdx, RectPx rect, SpriteLayer layer, uint16_t order, glm::vec4 uv, Color color = {255, 255, 255, 255});
    export uint32_t CreateSprite(uint32_t sheetIndex, const Rectf &screenRect, SpriteLayer layer = SpriteLayer::Background, uint16_t order = 0, const Vec4f &uv = {0.f, 0.f, 1.f, 1.f});
    export uint32_t CreateSprite(uint32_t sheetIndex, const Rectf &screenRect, SpriteLayer layer = SpriteLayer::Background, uint16_t order = 0, const glm::vec4 &uv = {0.f, 0.f, 1.f, 1.f});

    export uint32_t CreateSprite(const Rectf &screenRect, const std::string &path, SpriteLayer layer = SpriteLayer::Background, uint16_t order = 0, const Vec4f &uv = {0.f, 0.f, 1.f, 1.f});

    export void DestroySprite(uint32_t spriteIndex);
    export void DestroySpriteSheet(uint32_t spriteIndex);

    export Text_Box SetSpriteRectFromWindowCoords(Text_Box texture);
    export void SetSpriteLayer(Text_Box texture);
    export void SetSpriteLayer(const uint32_t &idx, SpriteLayer layer);
    export void SetSpriteRectFromWindowCoords(uint32_t idx, Rectf rect);
    export void SetSpriteRectFromWindowCoords(uint32_t idx, int x, int y, int w, int h);


    export void SetSpritesheetVisible(uint32_t sheetIndex, bool visible);
    export void SetSpriteVisible(uint32_t spriteIndex, bool visible);

    export void DrawFrame();
    export void Shutdown();
    export void RequestRedraw();
    export std::vector<std::string> GetGPUList();





    //internal
    static void RecordCommandBufferForSwapImage(const VulkanState& vk, uint32_t swapImageIndex);
    static void CreateTextureViewAndSampler(VulkanState& vk, Spritesheet& tex);
    static void LoadSpritesheet(VulkanState& vk, Spritesheet& outSheet, int texWidth, int texHeight, stbi_uc* pixels);
    static void AllocateTextureDescriptorSet(const VulkanState& vk, Spritesheet& tex);
    static void UpdateTextureDescriptor(const VulkanState& vk, const Spritesheet& tex);

    static VkCommandBuffer BeginSingleTimeCommands(const VulkanState& vk);
    static void EndSingleTimeCommands(const VulkanState& vk, VkCommandBuffer cmd);
    static void CreateBuffer(const VulkanState& vk, VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
    static void CopyBuffer(VulkanState& vk, VkBuffer src, VkBuffer dst, VkDeviceSize size);
    static void CopyBufferToImage(VulkanState& vk, VkBuffer buffer, VkImage image, uint32_t width, uint32_t height);
    static void TransitionImageLayout(VulkanState& vk, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout);


    ////////////////////
    //  REDNER TO TEXTURE
    //?///////////////////////

    //public
    export size_t LoadColor(uint8_t r, uint8_t g, uint8_t b);
    export size_t LoadColor(Color color);
    export uint32_t CreateRenderTarget(uint32_t w, uint32_t h);
    export void RenderSpritesToTarget(uint32_t targetIndex);
    export uint32_t CreateSpriteFromRenderTarget(uint32_t rtIndex, const RectPx& rect, SpriteLayer layer);
    export uint32_t CreateRenderTargetSprite(uint32_t rtIndex, const RectPx& screenRect, SpriteLayer layer);
    export uint32_t CreateRenderTargetSprite(uint32_t rtIndex, const Rectf& screenRect, SpriteLayer layer);
    export uint32_t CreateSolidColorSpritesheet(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);
    export uint32_t AddContentToRenderTarget(uint32_t rtIndex, uint32_t sheetIndex, const RectPx& rectInRTT, const glm::vec4& uv, SpriteLayer layer, Color color = {255, 255, 255, 255});
    export uint32_t RenderRectToTexture(const Rectf &rect,  bool filled, Colors color, SpriteLayer layer, float thicknessPx = 3.0f);
    export void Create_Cursor(const char* path);

    //internal
    static void RecordCommandBufferForRenderTarget(VulkanState& vk, RenderTarget& rt, VkCommandBuffer cmd);
    uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);
    static void UpdateRenderTargetDescriptor(VulkanState& vk, RenderTarget& rt);
    static void AllocateRenderTargetDescriptor(VulkanState& vk, RenderTarget& rt);
    static void CreateRenderTargetFramebuffer(VulkanState& vk, RenderTarget& rt);
    static void CreateRenderTargetView(VulkanState& vk, RenderTarget& rt);
    static void CreateRenderTargetImage(VulkanState& vk, RenderTarget& rt, uint32_t w, uint32_t h);





    inline void VkCheck(VkResult result, const char* expr)
    {
        if (result != VK_SUCCESS) {
            char msg[256];
            std::snprintf(
                msg, sizeof(msg),
                "Vulkan error %d at %s",
                result, expr
            );
            throw std::runtime_error(msg);
        }
    }

    #define VK_CHECK(x) VkCheck((x), #x)





    void Create_Cursor(const char* path)
    {
        auto surface = SDL_LoadSurface(path);
        auto cursor = SDL_CreateColorCursor(surface, 0, 0);
        SDL_DestroySurface(surface);
        SDL_SetCursor(cursor);

        Sprite s{};
        s.alive = false;
        vk_state.sprites.push_back(s);
        vk_state.spriteVisible.push_back(false);
    }



    size_t LoadColor(uint8_t r, uint8_t g, uint8_t b)
    {
        return vk_state.colors.push_runtime(CreateSolidColorSpritesheet(r,g,b,255));
    };

    size_t LoadColor(Color color)
    {
        return vk_state.colors.push_runtime(CreateSolidColorSpritesheet(color.r,color.g,color.b,255));
    };


    std::vector<std::string> GetGPUList() {
        std::vector<std::string> gpuStrs;
        //iterate vector
        std::cout << "Available Vulkan GPUs:\n";
        for (uint32_t i = 0; i < vk_state.gpus.size(); ++i) {
            VkPhysicalDeviceProperties props;
            vkGetPhysicalDeviceProperties(vk_state.gpus[i], &props);

            gpuStrs.emplace_back(props.deviceName);
            std::cout << i << ": " << props.deviceName
            << " | Vulkan API: "
            << VK_VERSION_MAJOR(props.apiVersion) << "."
            << VK_VERSION_MINOR(props.apiVersion) << "."
            << VK_VERSION_PATCH(props.apiVersion)
            << "\n";
        }

        return gpuStrs;
    }

    //Doesn't quite work
    uint32_t CreateSprite(const Rectf &screenRect, const std::string &path, SpriteLayer layer, uint16_t order, const Vec4f &uv)
    {

        uint32_t sheetIndex;
        if (vk_state.spritesheet_map.contains(path))
            sheetIndex = vk_state.spritesheet_map[path];
        else
            sheetIndex = CreateSpritesheet(path.c_str());

        return CreateSprite(sheetIndex, RectPx{screenRect.pos.x, screenRect.pos.y, screenRect.w, screenRect.h}, layer, order, glm::vec4({uv.x, uv.y, uv.z, uv.w}));
    }



    uint32_t CreateSprite(uint32_t sheetIndex, const Rectf &screenRect, SpriteLayer layer, uint16_t order, const Vec4f &uv)
    {
        return CreateSprite(sheetIndex, RectPx{screenRect.pos.x, screenRect.pos.y, screenRect.w, screenRect.h}, layer, order, glm::vec4({uv.x, uv.y, uv.z, uv.w}));
    }


    uint32_t CreateSprite(uint32_t sheetIndex, const Rectf &screenRect, SpriteLayer layer, uint16_t order, const glm::vec4 &uv)
    {
        return CreateSprite(sheetIndex, RectPx{screenRect.pos.x, screenRect.pos.y, screenRect.w, screenRect.h}, layer, order, uv);
    }


    // uint32_t CreateSprite(uint32_t sheetIndex, const RectPx &screenRect, SpriteLayer layer, uint16_t order, const glm::vec4 &uv)
    uint32_t CreateSprite(uint32_t sheetIndex, RectPx screenRect, SpriteLayer layer, uint16_t order, glm::vec4 uv, Color color)
    {
        if (sheetIndex >= vk_state.spritesheets.size())
            throw std::runtime_error("spritesheet index out of range");


        Sprite s{};
        s.sheetIndex = sheetIndex;
        s.rectPx = screenRect;
        s.uv = uv;
        s.color = color;
        s.layer = layer;
        s.order = order;

        uint32_t index;

        if (!vk_state.gFreeSpriteSlots.empty())
        {
            index = vk_state.gFreeSpriteSlots.back();
            vk_state.gFreeSpriteSlots.pop_back();

            vk_state.sprites[index] = s;
            vk_state.spriteVisible[index] = true;
        }
        else
        {
            index = vk_state.sprites.size();

            vk_state.sprites.push_back(s);
            vk_state.spriteVisible.push_back(true);
        }

        vk_state.gSpriteDrawOrder.emplace_back(index);
        RequestRedraw();
        return index;
    }

    void DestroySprite(uint32_t spriteIndex)
    {
        if (spriteIndex >= vk_state.sprites.size())
            throw std::runtime_error("invalid sprite deleted bad index!!!");


        if (spriteIndex == 0)
            throw std::runtime_error("invalid sprite deleted index 0!!!");



        Sprite& s = vk_state.sprites[spriteIndex];

        if (!s.alive)
            return;

        s.alive = false;
        vk_state.spriteVisible[spriteIndex] = false;
        vk_state.gFreeSpriteSlots.push_back(spriteIndex);

        RequestRedraw();
    }

    void DestroySpriteSheet(uint32_t spriteIndex)
    {
        if (spriteIndex >= vk_state.spritesheets.size())
            throw std::runtime_error("invalid sprite deleted bad index!!!");


        if (spriteIndex == 0)
            throw std::runtime_error("invalid sprite deleted index 0!!!");


        Spritesheet& s = vk_state.spritesheets[spriteIndex];

        printf("DestroySpriteSheet not yet implemented\n");
    }


    uint32_t CreateSolidColorSpritesheet(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
    {
        VulkanState& vk = Get_State();

        const uint32_t index = static_cast<uint32_t>(vk.spritesheets.size());
        vk.spritesheets.emplace_back();
        vk.spritesheetVisible.push_back(true);
        Spritesheet& sheet = vk.spritesheets.back();

        // 1×1 white pixel (RGBA)
        unsigned char pixel[4] = {
            static_cast<unsigned char>(r),
            static_cast<unsigned char>(g),
            static_cast<unsigned char>(b),
            static_cast<unsigned char>(a)
        };

        // Fill in the Spritesheet fields manually
        sheet.width  = 1;
        sheet.height = 1;

        // Create Vulkan image (same format you're using for swapchain / render targets)
        VkImageCreateInfo imgInfo{};
        imgInfo.sType       = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imgInfo.imageType   = VK_IMAGE_TYPE_2D;
        imgInfo.format      = vk.swapFormat;           // ← important: must match what your render pass expects
        imgInfo.extent      = {1, 1, 1};
        imgInfo.mipLevels   = 1;
        imgInfo.arrayLayers = 1;
        imgInfo.samples     = VK_SAMPLE_COUNT_1_BIT;
        imgInfo.tiling      = VK_IMAGE_TILING_OPTIMAL;
        imgInfo.usage       = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        imgInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        VK_CHECK(vkCreateImage(vk.device, &imgInfo, nullptr, &sheet.image));

        VkMemoryRequirements memReq{};
        vkGetImageMemoryRequirements(vk.device, sheet.image, &memReq);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize  = memReq.size;
        allocInfo.memoryTypeIndex = FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        VK_CHECK(vkAllocateMemory(vk.device, &allocInfo, nullptr, &sheet.memory));
        VK_CHECK(vkBindImageMemory(vk.device, sheet.image, sheet.memory, 0));

        // Upload pixel data
        TransitionImageLayout(vk, sheet.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

        VkBuffer stagingBuffer;
        VkDeviceMemory stagingMemory;
        CreateBuffer(vk, 4 * sizeof(unsigned char), VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                     stagingBuffer, stagingMemory);

        void* data;
        vkMapMemory(vk.device, stagingMemory, 0, 4, 0, &data);
        memcpy(data, pixel, 4);
        vkUnmapMemory(vk.device, stagingMemory);

        CopyBufferToImage(vk, stagingBuffer, sheet.image, 1, 1);

        vkDestroyBuffer(vk.device, stagingBuffer, nullptr);
        vkFreeMemory(vk.device, stagingMemory, nullptr);

        TransitionImageLayout(vk, sheet.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                              VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        // Create view + sampler + descriptor
        CreateTextureViewAndSampler(vk, sheet);
        AllocateTextureDescriptorSet(vk, sheet);
        UpdateTextureDescriptor(vk, sheet);

        vk.spritesheet_map["solid_white"] = index;
        return index;
    }

    uint32_t CreateSpritesheet(const std::string &path)
    {
        return CreateSpritesheet(path.c_str());
    }


    // Create a new texture and return the index of the pools' static array
    uint32_t CreateSpritesheet(const char* path)
    {
        vkDeviceWaitIdle(vk_state.device); // still okay for now

        auto &g = vk_state.spritesheet_map;

        std::string pathStr = (std::string)path;
        if (g.contains(pathStr))
            return g.at(path);

        const uint32_t index = static_cast<uint32_t>(vk_state.spritesheets.size());
        vk_state.spritesheets.emplace_back();
        vk_state.spritesheetVisible.push_back(true);
        Spritesheet& sheet = vk_state.spritesheets.back();
        vk_state.spritesheet_map.emplace(pathStr, index);

        // Load image (reuse your existing LoadTexture logic)
        int w = 0, h = 0, c = 0;
        stbi_uc* pixels = stbi_load(path, &w, &h, &c, STBI_rgb_alpha);
        if (!pixels)
        {
            printf("Failed to load spritesheet %s\n", path);
            pixels = stbi_load("assets/icons/default.jpg", &w, &h, &c, STBI_rgb_alpha);
        }
        else
        {
            if (DEBUG)
                printf("Successfully loaded spritesheet %s\n", path);
        }

        sheet.width = w;
        sheet.height = h;

        // --- create VkImage, upload, transitions ---
        LoadSpritesheet(vk_state, sheet, w, h, pixels);
        CreateTextureViewAndSampler(vk_state, sheet);
        AllocateTextureDescriptorSet(vk_state, sheet);
        UpdateTextureDescriptor(vk_state, sheet);

        return index;
    }





    export void SetSpriteVisible(uint32_t spriteIndex, bool visible)
    {
        if (spriteIndex < vk_state.spriteVisible.size()) {
            vk_state.spriteVisible[spriteIndex] = visible;
            RequestRedraw();
        }
    }


    export void SetSpritesheetVisible(uint32_t sheetIndex, bool visible)
    {
        if (sheetIndex < vk_state.spritesheetVisible.size()) {
            vk_state.spritesheetVisible[sheetIndex] = visible;
            RequestRedraw();
        }
    }


    export Rectf GetSpriteSheetRect(const uint32_t &spriteIndex)
    {
        auto r = vk_state.sprites.at(spriteIndex).rectPx;
        Rectf rf = {r.x, r.y, (float)r.w, (float)r.h};
        return rf;
    }

    export Rectf GetSpriteRect(const uint32_t &spriteIndex)
    {
        auto r = vk_state.sprites.at(spriteIndex).rectPx;
        Rectf rf = {r.x, r.y, (float)r.w, (float)r.h};
        return rf;
    }



    glm::vec4 SpriteUV_FromPixels(
        const Spritesheet& sheet,
        uint32_t x, uint32_t y,
        uint32_t w, uint32_t h)
    {
        float u0 = float(x) / float(sheet.width);
        float v0 = float(y) / float(sheet.height);
        float u1 = float(x + w) / float(sheet.width);
        float v1 = float(y + h) / float(sheet.height);
        return { u0, v0, u1, v1 };
    }


    static void AllocateTextureDescriptorSet(const VulkanState& vk, Spritesheet& tex)
    {
        if (vk.descriptorPool == VK_NULL_HANDLE)
            throw std::runtime_error("AllocateTextureDescriptorSet: descriptorPool is null");
        if (vk.descriptorSetLayout == VK_NULL_HANDLE)
            throw std::runtime_error("AllocateTextureDescriptorSet: descriptorSetLayout is null");

        VkDescriptorSetAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        alloc.descriptorPool = vk.descriptorPool;
        alloc.descriptorSetCount = 1;
        alloc.pSetLayouts = &vk.descriptorSetLayout;

        if (vkAllocateDescriptorSets(vk.device, &alloc, &tex.descriptorSet) != VK_SUCCESS) {
            throw std::runtime_error("Failed to allocate texture descriptor set");
            // printf("Failed to allocate texture descriptor set\n");
        }
    }


    static void UpdateTextureDescriptor(const VulkanState& vk, const Spritesheet& tex)
    {
        if (tex.descriptorSet == VK_NULL_HANDLE) throw std::runtime_error("UpdateTextureDescriptor: descriptorSet is null");
        if (tex.view == VK_NULL_HANDLE) throw std::runtime_error("UpdateTextureDescriptor: view is null");
        if (tex.sampler == VK_NULL_HANDLE) throw std::runtime_error("UpdateTextureDescriptor: sampler is null");

        VkDescriptorImageInfo img{};
        img.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        img.imageView = tex.view;
        img.sampler = tex.sampler;

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = tex.descriptorSet;
        write.dstBinding = 0;
        write.dstArrayElement = 0;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.descriptorCount = 1;
        write.pImageInfo = &img;

        vkUpdateDescriptorSets(vk.device, 1, &write, 0, nullptr);
    }




    static void RecordCommandBufferForSwapImage(const VulkanState &vk, uint32_t swapImageIndex)
    {
        VkCommandBuffer cmd = vk.commandBuffers[swapImageIndex];

        // Reset and begin
        vkResetCommandBuffer(cmd, 0);

        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        VK_CHECK(vkBeginCommandBuffer(cmd, &begin));

        // Clear to black (or change for debug)
        VkClearValue clear{};
        clear.color = {{0.0f, 0.0f, 0.0f, 1.0f}};

        VkRenderPassBeginInfo rp{};
        rp.sType           = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rp.renderPass      = vk.renderPass;
        rp.framebuffer     = vk.framebuffers[swapImageIndex];
        rp.renderArea      = {{0, 0}, vk.swapExtent};
        rp.clearValueCount = 1;
        rp.pClearValues    = &clear;

        vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);

        // Bind pipeline once
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, vk.pipeline);

        // Set dynamic viewport & scissor for main screen
        VkViewport viewport{};
        viewport.x        = 0.0f;
        viewport.y        = 0.0f;
        viewport.width    = static_cast<float>(vk.swapExtent.width);
        viewport.height   = static_cast<float>(vk.swapExtent.height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        vkCmdSetViewport(cmd, 0, 1, &viewport);

        VkRect2D scissor{};
        scissor.offset = {0, 0};
        scissor.extent = vk.swapExtent;
        vkCmdSetScissor(cmd, 0, 1, &scissor);

        // Bind the global quad vertex buffer (even if using gl_VertexIndex, it's safe)
        VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(cmd, 0, 1, &vk.vertexBuffer, offsets);

        const float screenW = static_cast<float>(vk.swapExtent.width);
        const float screenH = static_cast<float>(vk.swapExtent.height);

        // Track last bound descriptor to avoid redundant binds
        VkDescriptorSet lastBoundDescriptor = VK_NULL_HANDLE;

        // Draw all visible, alive sprites in sorted order
        for (uint32_t drawIndex : vk.gSpriteDrawOrder)
        {
            const Sprite& sprite = vk.sprites[drawIndex];

            if (!sprite.alive)                               continue;
            if (drawIndex >= vk.spriteVisible.size() ||
                !vk.spriteVisible[drawIndex])                continue;
            if (sprite.target != SpriteTarget::Screen)       continue;  // only screen in this pass

            // Choose descriptor: custom (RTT) if present, else spritesheet
            VkDescriptorSet descriptorToBind = VK_NULL_HANDLE;

            if (sprite.descriptorSet != VK_NULL_HANDLE)
            {
                // RTT / special case
                descriptorToBind = sprite.descriptorSet;
                // printf("TEXT SPRITE ID: %d descriptorSet bound in DrawFrame()\n", drawIndex);
            }
            else if (sprite.sheetIndex < vk.spritesheets.size())
            {
                const auto& sheet = vk.spritesheets[sprite.sheetIndex];
                if (sheet.descriptorSet == VK_NULL_HANDLE)   continue;
                if (sprite.sheetIndex < vk.spritesheetVisible.size() &&
                    !vk.spritesheetVisible[sprite.sheetIndex]) continue;

                descriptorToBind = sheet.descriptorSet;
            }
            else
            {
                // Invalid sheet — skip
                continue;
            }

            // Bind only if changed
            if (descriptorToBind != lastBoundDescriptor)
            {
                vkCmdBindDescriptorSets(
                    cmd,
                    VK_PIPELINE_BIND_POINT_GRAPHICS,
                    vk.pipelineLayout,
                    0, 1,
                    &descriptorToBind,
                    0, nullptr
                );
                lastBoundDescriptor = descriptorToBind;
            }

            // Push constants (screen size is always main swapchain size here)
            PushConstants2D pc{};
            pc.rectPx[0] = sprite.rectPx.x;
            pc.rectPx[1] = sprite.rectPx.y;
            pc.rectPx[2] = sprite.rectPx.w;
            pc.rectPx[3] = sprite.rectPx.h;

            pc.uv[0] = sprite.uv.x;
            pc.uv[1] = sprite.uv.y;
            pc.uv[2] = sprite.uv.z;
            pc.uv[3] = sprite.uv.w;

            pc.screenPx[0] = screenW;
            pc.screenPx[1] = screenH;


            pc.color[0] = sprite.color.Normalize(sprite.color.r);
            pc.color[1] = sprite.color.Normalize(sprite.color.g);
            pc.color[2] = sprite.color.Normalize(sprite.color.b);
            pc.color[3] = sprite.color.Normalize(sprite.color.a);

            vkCmdPushConstants(
                cmd,
                vk.pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                0,
                sizeof(PushConstants2D),
                &pc
            );

            vkCmdDraw(cmd, 6, 1, 0, 0);
        }

        vkCmdEndRenderPass(cmd);
        VK_CHECK(vkEndCommandBuffer(cmd));
    }







    static inline uint32_t MakeSortKey(const Sprite& s)
    {
        return (uint32_t(s.layer) << 16) | uint32_t(s.order);
    }


    export void RenderToTexture()
    {
        for (uint32_t i = 0; i < vk_state.renderTargets.size(); ++i)
        {
            auto& rt = vk_state.renderTargets[i];
            if (!rt.dirty) continue;

            RenderSpritesToTarget(i);
            rt.dirty = false;
        }
    }


    static void BuildSpriteDrawOrderIfDirty()
    {
        if (!gSortDirty.exchange(false, std::memory_order_relaxed))
            return;

        vk_state.gSpriteDrawOrder.clear();
        vk_state.gSpriteDrawOrder.reserve(vk_state.sprites.size());

        for (uint32_t i = 0; i < vk_state.sprites.size(); ++i)
        {
            if (!vk_state.sprites[i].alive) continue;
            if (i < vk_state.spriteVisible.size() && !vk_state.spriteVisible[i]) continue;
            vk_state.gSpriteDrawOrder.push_back(i);
        }

        std::sort(vk_state.gSpriteDrawOrder.begin(), vk_state.gSpriteDrawOrder.end(),
                  [](uint32_t a, uint32_t b)
                  {
                      return MakeSortKey(vk_state.sprites[a]) < MakeSortKey(vk_state.sprites[b]);
                  });
    }

    void PrepareDrawOrder(VulkanState& vk) {
        vk.gSpriteDrawOrder.clear();

        for (uint32_t i = 0; i < vk.sprites.size(); ++i) {
            const Sprite& s = vk.sprites[i];
            if (s.alive && vk.spriteVisible[i]) {
                vk.gSpriteDrawOrder.push_back(i);
            }
        }

        // Sort by layer then order (stable to preserve creation order within same layer)
        std::stable_sort(vk.gSpriteDrawOrder.begin(), vk.gSpriteDrawOrder.end(),
            [&vk](uint32_t a, uint32_t b) {
                const Sprite& sa = vk.sprites[a];
                const Sprite& sb = vk.sprites[b];
                if (sa.layer != sb.layer) {
                    return static_cast<uint16_t>(sa.layer) < static_cast<uint16_t>(sb.layer);
                }
                return sa.order < sb.order;
            });

        // printf("[DRAW ORDER] Rebuilt with %zu sprites\n", vk.gSpriteDrawOrder.size());
    }


    //Draws all the textures to the screen
    void DrawFrame() {
        // PrepareDrawOrder(vk_state);

        BuildSpriteDrawOrderIfDirty();   // <-- MOVE THIS UP

        vkWaitForFences(vk_state.device, 1, &vk_state.inFlight, VK_TRUE, UINT64_MAX);
        vkResetFences(vk_state.device, 1, &vk_state.inFlight);


        uint32_t image = 0;
        VkResult r = vkAcquireNextImageKHR(
            vk_state.device, vk_state.swapchain, UINT64_MAX, vk_state.imageAvailable, VK_NULL_HANDLE, &image
        );
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) {
            throw std::runtime_error("vkAcquireNextImageKHR failed");
        }
        if (image >= vk_state.commandBuffers.size()) {
            throw std::runtime_error("Acquired swapchain image index out of range");
        }


        //sort draw order

        if (gSortDirty.exchange(false, std::memory_order_relaxed))
        {
            // only sort when needed
            vk_state.gSpriteDrawOrder.clear();
            vk_state.gSpriteDrawOrder.reserve(vk_state.sprites.size());

            for (uint32_t i = 0; i < vk_state.sprites.size(); ++i)
            {
                if (!vk_state.sprites[i].alive)
                    continue;

                if (i < vk_state.spriteVisible.size() &&
                    !vk_state.spriteVisible[i])
                    continue;

                vk_state.gSpriteDrawOrder.push_back(i);
            }

            std::sort(
                vk_state.gSpriteDrawOrder.begin(),
                vk_state.gSpriteDrawOrder.end(),
                [](uint32_t a, uint32_t b)
                {
                    const Sprite& A = vk_state.sprites[a];
                    const Sprite& B = vk_state.sprites[b];

                    return MakeSortKey(A) < MakeSortKey(B);
                }
            );

            if (DEBUG)
                printf("Draw order size: %zu\n", vk_state.gSpriteDrawOrder.size());

            for (size_t i = 0; i < vk_state.gSpriteDrawOrder.size(); ++i) {
                uint32_t idx = vk_state.gSpriteDrawOrder[i];
                const auto& s = vk_state.sprites[idx];
                if (DEBUG)
                    printf("  [%zu] sprite %u | target=%d | alive=%d | sheet=%d | customDS=%p\n",
                       i, idx,
                       (int)s.target,
                       s.alive,
                       s.sheetIndex,
                       (void*)s.descriptorSet);
            }
        }


        RecordCommandBufferForSwapImage(vk_state, image);

        VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

        VkSubmitInfo submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.waitSemaphoreCount = 1;
        submit.pWaitSemaphores = &vk_state.imageAvailable;
        submit.pWaitDstStageMask = &waitStage;
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &vk_state.commandBuffers[image];
        submit.signalSemaphoreCount = 1;
        submit.pSignalSemaphores = &vk_state.renderFinished;

        r = vkQueueSubmit(vk_state.graphicsQueue, 1, &submit, vk_state.inFlight);
        if (r != VK_SUCCESS) {
            throw std::runtime_error("vkQueueSubmit failed");
        }

        VkPresentInfoKHR present{};
        present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        present.swapchainCount = 1;
        present.pSwapchains = &vk_state.swapchain;
        present.pImageIndices = &image;
        present.waitSemaphoreCount = 1;
        present.pWaitSemaphores = &vk_state.renderFinished;

        r = vkQueuePresentKHR(vk_state.presentQueue, &present);
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR && r != VK_ERROR_OUT_OF_DATE_KHR) {
            throw std::runtime_error("vkQueuePresentKHR failed");
        }
    }


    uint32_t FindMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) {
        VkPhysicalDeviceMemoryProperties memProperties;
        vkGetPhysicalDeviceMemoryProperties(vk_state.physicalDevice, &memProperties);

        for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
            if ((typeFilter & (1 << i)) &&
                (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
                return i;
                }
        }

        throw std::runtime_error("Failed to find suitable memory type!");
    }


    static void CreateBuffer(const VulkanState& vk,
                             VkDeviceSize size,
                             VkBufferUsageFlags usage,
                             VkMemoryPropertyFlags properties,
                             VkBuffer& buffer,
                             VkDeviceMemory& bufferMemory)
    {
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateBuffer(vk.device, &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create buffer");
        }

        VkMemoryRequirements memReq{};
        vkGetBufferMemoryRequirements(vk.device, buffer, &memReq);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memReq.size;
        allocInfo.memoryTypeIndex = FindMemoryType(memReq.memoryTypeBits, properties);

        if (vkAllocateMemory(vk.device, &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS) {
            throw std::runtime_error("Failed to allocate buffer memory");
        }

        vkBindBufferMemory(vk.device, buffer, bufferMemory, 0);
    }


    static VkCommandBuffer BeginSingleTimeCommands(const VulkanState& vk)
    {
        VkCommandBufferAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        alloc.commandPool = vk.commandPool;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc.commandBufferCount = 1;

        VkCommandBuffer cmd = VK_NULL_HANDLE;
        vkAllocateCommandBuffers(vk.device, &alloc, &cmd);

        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

        vkBeginCommandBuffer(cmd, &begin);
        return cmd;
    }

    static void EndSingleTimeCommands(const VulkanState& vk, VkCommandBuffer cmd)
    {
        VK_CHECK(vkEndCommandBuffer(cmd));

        VkFence fence = VK_NULL_HANDLE;
        VkFenceCreateInfo fi{ VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
        VK_CHECK(vkCreateFence(vk.device, &fi, nullptr, &fence));

        VkSubmitInfo submit{ VK_STRUCTURE_TYPE_SUBMIT_INFO };
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;

        VK_CHECK(vkQueueSubmit(vk.graphicsQueue, 1, &submit, fence));
        VK_CHECK(vkWaitForFences(vk.device, 1, &fence, VK_TRUE, UINT64_MAX));

        vkDestroyFence(vk.device, fence, nullptr);
        vkFreeCommandBuffers(vk.device, vk.commandPool, 1, &cmd);
    }



    static void TransitionImageLayout(
        VulkanState& vk,
        VkImage image,
        VkImageLayout oldLayout,
        VkImageLayout newLayout)
    {
        VkCommandBuffer cmd = BeginSingleTimeCommands(vk);

        VkImageMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;

        barrier.oldLayout = oldLayout;
        barrier.newLayout = newLayout;

        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

        barrier.image = image;

        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;

        VkPipelineStageFlags srcStage;
        VkPipelineStageFlags dstStage;

        // -------- UNDEFINED → COLOR ATTACHMENT --------
        if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
            newLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
        {
            barrier.srcAccessMask = 0;
            barrier.dstAccessMask =
                VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

            srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            dstStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        }

        // -------- COLOR ATTACHMENT → SHADER READ --------
        else if (oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL &&
                 newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        {
            barrier.srcAccessMask =
                VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

            barrier.dstAccessMask =
                VK_ACCESS_SHADER_READ_BIT;

            srcStage =
                VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

            dstStage =
                VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        }

        // -------- UNDEFINED → TRANSFER DST (optional) --------
        else if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
                 newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)
        {
            barrier.srcAccessMask = 0;
            barrier.dstAccessMask =
                VK_ACCESS_TRANSFER_WRITE_BIT;

            srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
            dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        }

        // -------- TRANSFER DST → SHADER READ --------
        else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL &&
                 newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        {
            barrier.srcAccessMask =
                VK_ACCESS_TRANSFER_WRITE_BIT;

            barrier.dstAccessMask =
                VK_ACCESS_SHADER_READ_BIT;

            srcStage =
                VK_PIPELINE_STAGE_TRANSFER_BIT;

            dstStage =
                VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        }

        else
        {
            throw std::runtime_error("Unsupported layout transition!");
        }

        vkCmdPipelineBarrier(
            cmd,
            srcStage,
            dstStage,
            0,
            0, nullptr,
            0, nullptr,
            1, &barrier
        );

        EndSingleTimeCommands(vk, cmd);
    }


    static void CopyBufferToImage(VulkanState& vk,
                                  VkBuffer buffer,
                                  VkImage image,
                                  uint32_t width,
                                  uint32_t height)
    {
        VkCommandBuffer cmd = BeginSingleTimeCommands(vk);

        VkBufferImageCopy region{};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;     // tightly packed
        region.bufferImageHeight = 0;   // tightly packed
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.mipLevel = 0;
        region.imageSubresource.baseArrayLayer = 0;
        region.imageSubresource.layerCount = 1;
        region.imageOffset = {0, 0, 0};
        region.imageExtent = {width, height, 1};

        vkCmdCopyBufferToImage(cmd, buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

        EndSingleTimeCommands(vk, cmd);
    }

    void MarkSortDirty() {
        gSortDirty.store(true, std::memory_order_relaxed);
    }



    export void RequestRedraw()
    {
        gNeedsRedraw.store(true, std::memory_order_relaxed);
        MarkSortDirty();
    }

    export bool ConsumeRedrawRequest()
    {
        return gNeedsRedraw.exchange(false, std::memory_order_relaxed);
    }

    Text_Box SetSpriteRectPx(Text_Box texture)
    {
        if (!vk_state.sprites[texture.texture.idx].alive)
            return texture;


        if (texture.texture.idx >= vk_state.sprites.size())
            throw std::runtime_error("sprite index out of range");

        vk_state.sprites[texture.texture.idx].rectPx = texture.rect;
        RequestRedraw();
        return texture;
    }

    void SetSpriteRectPx(uint32_t idx, int x, int y, int w, int h)
    {
        if (!vk_state.sprites[idx].alive)
            return;


        if (idx >= vk_state.sprites.size())
            throw std::runtime_error("sprite index out of range");

        vk_state.sprites[idx].rectPx = RectPx(x,y,w,h);
        RequestRedraw();
    }

    void SetSpriteLayer(Text_Box texture)
    {
        if (texture.texture.idx >= vk_state.sprites.size()) return;
        vk_state.sprites[texture.texture.idx].layer = texture.texture.layer;
        MarkSortDirty();
        RequestRedraw();
    }




    void SetSpriteLayer(const uint32_t &idx, SpriteLayer layer)
    {
        if (idx >= vk_state.sprites.size()) return;
        vk_state.sprites[idx].layer = layer;
        MarkSortDirty();
        RequestRedraw();
    }




    void SetSpriteRectFromWindowCoords(uint32_t idx, Rectf rect)
    {
        SetSpriteRectFromWindowCoords(idx, rect.pos.x, rect.pos.y, rect.w, rect.h);
    }


    void SetSpriteRectFromWindowCoords(uint32_t idx, int x, int y, int w, int h)
    {
        if (!vk_state.window) return;
        if (idx >= vk_state.sprites.size()) return;

        int winW = 0, winH = 0;
        int pixW = 0, pixH = 0;

        SDL_GetWindowSize(vk_state.window, &winW, &winH);
        SDL_GetWindowSizeInPixels(vk_state.window, &pixW, &pixH);

        if (winW <= 0 || winH <= 0 || pixW <= 0 || pixH <= 0) return;

        const float sx = float(pixW) / float(winW);
        const float sy = float(pixH) / float(winH);

        SetSpriteRectPx(
            idx, x, y, w, h
        );
    }


    Text_Box SetSpriteRectFromWindowCoords(Text_Box texture)
    {
        if (!vk_state.window) return texture;
        if (texture.texture.idx >= vk_state.sprites.size()) return texture;

        int winW = 0, winH = 0;
        int pixW = 0, pixH = 0;

        SDL_GetWindowSize(vk_state.window, &winW, &winH);
        SDL_GetWindowSizeInPixels(vk_state.window, &pixW, &pixH);

        if (winW <= 0 || winH <= 0 || pixW <= 0 || pixH <= 0) return texture;

        const float sx = float(pixW) / float(winW);
        const float sy = float(pixH) / float(winH);

        SetSpriteLayer(texture);
        SetSpriteRectPx(
            texture
        );

        return texture;
    }


    // -------------------------
    // Texture creation for any Texture struct
    // -------------------------
    static void LoadSpritesheet(VulkanState& vk, Spritesheet& outSheet, int texWidth, int texHeight, stbi_uc* pixels)
    {
        outSheet.width  = static_cast<uint32_t>(texWidth);
        outSheet.height = static_cast<uint32_t>(texHeight);

        VkDeviceSize imageSize = VkDeviceSize(texWidth) * texHeight * 4;

        VkBuffer staging = VK_NULL_HANDLE;
        VkDeviceMemory stagingMem = VK_NULL_HANDLE;

        CreateBuffer(
            vk,
            imageSize,
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            staging,
            stagingMem
        );

        void* data = nullptr;
        vkMapMemory(vk.device, stagingMem, 0, imageSize, 0, &data);
        std::memcpy(data, pixels, static_cast<size_t>(imageSize));
        vkUnmapMemory(vk.device, stagingMem);

        stbi_image_free(pixels);

        VkImageCreateInfo imageInfo{};
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.format = vk.swapFormat;
        imageInfo.extent = {
            static_cast<uint32_t>(texWidth),
            static_cast<uint32_t>(texHeight),
            1
        };
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;  // ← fixed

        VK_CHECK(vkCreateImage(vk.device, &imageInfo, nullptr, &outSheet.image));

        VkMemoryRequirements memReq{};
        vkGetImageMemoryRequirements(vk.device, outSheet.image, &memReq);

        VkMemoryAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc.allocationSize = memReq.size;
        alloc.memoryTypeIndex = FindMemoryType(memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        VK_CHECK(vkAllocateMemory(vk.device, &alloc, nullptr, &outSheet.memory));
        vkBindImageMemory(vk.device, outSheet.image, outSheet.memory, 0);

        // Transition to TRANSFER_DST_OPTIMAL first
        TransitionImageLayout(
            vk,
            outSheet.image,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
        );

        CopyBufferToImage(
            vk,
            staging,
            outSheet.image,
            outSheet.width,
            outSheet.height
        );

        // Then transition to SHADER_READ_ONLY_OPTIMAL
        TransitionImageLayout(
            vk,
            outSheet.image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        vkDestroyBuffer(vk.device, staging, nullptr);
        vkFreeMemory(vk.device, stagingMem, nullptr);
    }


    static void CreateTextureViewAndSampler(VulkanState& vk, Spritesheet& tex)
    {
        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = tex.image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = vk.swapFormat;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.layerCount = 1;

        if (vkCreateImageView(vk.device, &viewInfo, nullptr, &tex.view) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create texture image view");
        }

        VkSamplerCreateInfo samplerInfo{};
        samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        samplerInfo.magFilter = VK_FILTER_LINEAR;
        samplerInfo.minFilter = VK_FILTER_LINEAR;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;

        if (vkCreateSampler(vk.device, &samplerInfo, nullptr, &tex.sampler) != VK_SUCCESS) {
            throw std::runtime_error("Failed to create texture sampler");
        }
    }



    //////////////////////////////////////////////////////////////////////
    //
    //
    //
    //              RENDERING TO TEXTURE
    //
    //
    //
    ////////////////////////////////////////////////////////////////////////

    export void RenderToTargetTest() {
        //create render target
        uint32_t w = 128;
        uint32_t h = 128;

        auto gMinimapRT = CreateRenderTarget(w, h);

        // Add some content (example: draw full first spritesheet as debug)
        AddContentToRenderTarget(
            gMinimapRT,                             //
            0,                                      // spritesheet to clip from
            {32, 0, 64, 64},                        // render rect
            {0,0,1,1},                              // clip rect normalized
            SpriteLayer::Background                // render layer
        );

        //queue for rendering
        RectPx destRect = {1024, 64, 128, 128};
        RenderSpritesToTarget(gMinimapRT);


        CreateRenderTargetSprite(gMinimapRT, destRect, SpriteLayer::Button_Text);
    }


    uint32_t RenderRectToTexture(const Rectf &rect,  bool filled, Colors color, SpriteLayer layer, float thicknessPx)
    {
        using namespace Graphics;

        // Safety
        if (rect.w <= 0 || rect.h <= 0) return UINT32_MAX;

        // Create RT
        const uint32_t rtIndex = CreateRenderTarget(rect.w, rect.h);

        // Pick a "solid color" source.
        // In your code you already do this: Graphics::Get_State().colors[color]
        // That implies `colors[color]` is a spritesheet/texture index representing a solid color.
        const uint32_t solidSheet = Get_State().colors[color];

        auto addRect = [&](float x, float y, float rw, float rh) -> uint32_t
        {
            if (rw <= 0.0f) rw = 1.0f;
            if (rh <= 0.0f) rh = 1.0f;

            return AddContentToRenderTarget(
                rtIndex,
                solidSheet,                         // spritesheet/texture index
                RectPx{ x, y, rw, rh },              // RT-local pixel rect
                { 0.0f, 0.0f, 1.0f, 1.0f },          // full UV
                layer              // choose whatever layer you want inside the RT
            );
        };


        std::array<int, 4> lineIndexes;

        if (filled)
        {
            lineIndexes[0] = addRect(0.0f, 0.0f, float(rect.w), float(rect.h));
        }
        else
        {
            const float t = thicknessPx;
            // Top
            lineIndexes[0] = addRect(0.0f, 0.0f, float(rect.w), t);
            // Bottom
            lineIndexes[1] = addRect(0.0f, float(rect.h) - t, float(rect.w), t);
            // Left
            lineIndexes[2] = addRect(0.0f, t, t, float(rect.h) - 2.0f * t);
            // Right
            lineIndexes[3] = addRect(float(rect.w) - t, t, t, float(rect.h) - 2.0f * t);
        }

        // Actually render those sprites into the RT image
        RenderSpritesToTarget(rtIndex);


        auto idx = CreateRenderTargetSprite(rtIndex, rect, layer);

        // If you want the texture usable this frame, you already have the barrier to SHADER_READ_ONLY_OPTIMAL
        // in RenderSpritesToTarget().

        if (!filled)
        {
            for (auto i : lineIndexes)
                DestroySprite(i);
        }
        else
        {
            DestroySprite(lineIndexes[0]);
        }

        // Optional: if your engine is "render on demand"

        return idx;
    }


    // Call this ONCE to create the UI element that shows the minimap
    uint32_t CreateRenderTargetSprite(uint32_t rtIndex, const Rectf& screenRect, SpriteLayer layer)
    {
        RectPx rect = {screenRect.pos.x, screenRect.pos.y, screenRect.w, screenRect.h};
        return CreateRenderTargetSprite(rtIndex, rect, layer);
    }

    uint32_t CreateRenderTargetSprite(uint32_t rtIndex, const RectPx& screenRect, SpriteLayer layer)
    {
        uint32_t idx = CreateSprite(
            0,                        // dummy sheet — ignored anyway
            screenRect,
            layer,
            0,
            {0.0f, 0.0f, 1.0f, 1.0f}  // full texture
        );

        auto& sprite = vk_state.sprites[idx];


        // Just reuse the RT's existing descriptor set (this is the key)
        sprite.descriptorSet = vk_state.renderTargets[rtIndex].descriptorSet;

        if (sprite.descriptorSet == VK_NULL_HANDLE) {
            if (DEBUG)
                printf("[ERROR] RT %u has no descriptor set!\n", rtIndex);
        }

        sprite.target = SpriteTarget::Screen;
        sprite.alive = true;
        vk_state.spriteVisible[idx] = true;  // make sure it's drawn

        // No vkAllocateDescriptorSets or vkUpdateDescriptorSets here!
        // The RT's descriptor was already updated when the RT was created.

        RequestRedraw();
        return idx;
    }


    // Call this to add content TO the minimap (e.g. terrain tiles, player pos)
    uint32_t AddContentToRenderTarget(
        uint32_t rtIndex,
        uint32_t sheetIndex,
        const RectPx& rectInRTT,
        const glm::vec4& uv,
        SpriteLayer layer,
        Color color
        )
    {

        uint32_t sprite = CreateSprite(sheetIndex, rectInRTT, layer, 0, uv, color);

        auto& vk = vk_state;

        // This is usually already done inside CreateSprite, but make sure:
        vk.sprites[sprite].descriptorSet = vk.spritesheets[sheetIndex].descriptorSet;

        // These are correct and necessary
        vk.sprites[sprite].target = SpriteTarget::Offscreen;
        vk.spriteVisible[sprite] = true;

        vk.renderTargets[rtIndex].spriteIndices.push_back(sprite);

        if (DEBUG)
            printf("[CREATED OFFSCREEN] Sprite %u  sheet=%u  ds=%p\n",
               sprite, sheetIndex,
               (void*)vk.sprites[sprite].descriptorSet);

        return sprite;
    }

    uint32_t CreateSpriteFromRenderTarget(
            uint32_t rtIndex,
            const RectPx& rect,
            SpriteLayer layer)
    {
        Sprite s{};
        s.sheetIndex = UINT32_MAX; // special value
        // s.sheetIndex = 0;
        s.rectPx = rect;
        s.uv = {0,0,1,1};
        s.layer = layer;

        uint32_t index = vk_state.sprites.size();
        vk_state.sprites.push_back(s);
        vk_state.sprites.back().target = SpriteTarget::Offscreen;
        vk_state.spriteVisible.push_back(true);


        return index;
    }



    export uint32_t CreateRenderTarget(uint32_t w, uint32_t h)
    {
        if (w == 0 || h == 0) {
            if (DEBUG)
                printf("[ERROR] Attempted to create 0×%u render target - returning invalid\n", h);
            return UINT32_MAX;  // or throw, or return ~0U
        }

        RenderTarget rt{};

        CreateRenderTargetImage(vk_state, rt, w, h);
        CreateRenderTargetView(vk_state, rt);
        CreateRenderTargetFramebuffer(vk_state, rt);
        AllocateRenderTargetDescriptor(vk_state, rt);
        UpdateRenderTargetDescriptor(vk_state, rt);

        if (DEBUG)
            printf("[RT CREATE] index = %zu   size = %u×%u   image = %p   view = %p   fb = %p   descSet = %p\n",
               vk_state.renderTargets.size(),
               w, h,
               (void*)rt.image,
               (void*)rt.view,
               (void*)rt.framebuffer,
               (void*)rt.descriptorSet);

        vk_state.renderTargets.push_back(rt);

        return vk_state.renderTargets.size() - 1;
    }


    void RenderSpritesToTarget(uint32_t targetIndex) {
        auto& rt = vk_state.renderTargets[targetIndex];

        if (DEBUG)
            printf("[RT RENDER] Starting RT %u  size %ux%u  sprite count in list = %zu\n",
           targetIndex, rt.width, rt.height, rt.spriteIndices.size());

        if (rt.width == 0 || rt.height == 0 || rt.framebuffer == VK_NULL_HANDLE) {
            if (DEBUG)
                printf("[RT RENDER SKIP] Invalid RT %u (%ux%u)\n", targetIndex, rt.width, rt.height);
            return;
        }

        VkCommandBuffer cmd = BeginSingleTimeCommands(vk_state);



        // CRITICAL: Clear to transparent black (0,0,0,0)
        VkClearValue clear{};
        clear.color = {{0.0f, 0.0f, 0.0f, 0.0f}};


        VkRenderPassBeginInfo rpBegin{};
        rpBegin.sType               = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpBegin.renderPass          = vk_state.offscreenRenderPass;
        rpBegin.framebuffer         = rt.framebuffer;
        rpBegin.renderArea.offset   = {0, 0};
        rpBegin.renderArea.extent   = {rt.width, rt.height};
        rpBegin.clearValueCount     = 1;
        rpBegin.pClearValues        = &clear;

        vkCmdBeginRenderPass(cmd, &rpBegin, VK_SUBPASS_CONTENTS_INLINE);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, vk_state.offscreenPipeline);

        VkViewport vp{};
        vp.x        = 0.0f;
        vp.y        = 0.0f;
        vp.width    = float(rt.width);
        vp.height   = float(rt.height);
        vp.minDepth = 0.0f;
        vp.maxDepth = 1.0f;
        vkCmdSetViewport(cmd, 0, 1, &vp);

        VkRect2D sc{};
        sc.offset = {0, 0};
        sc.extent = {rt.width, rt.height};
        vkCmdSetScissor(cmd, 0, 1, &sc);

        // Now bind and draw your glyph sprites (the loop you already have)
        int drawnCount = 0;
        for (uint32_t drawIndex : rt.spriteIndices) {
            const Sprite& sprite = vk_state.sprites[drawIndex];


            if (sprite.target != SpriteTarget::Offscreen) {
                if (DEBUG)
                    printf("[SKIP OFFSCREEN] Sprite %u target not Offscreen\n", drawIndex);
                continue;
            }
            if (!sprite.alive) {
                if (DEBUG)
                    printf("[SKIP OFFSCREEN] Sprite %u not alive\n", drawIndex);
                continue;
            }
            if (!vk_state.spriteVisible[drawIndex]) {
                printf("[SKIP OFFSCREEN] Sprite %u not visible\n", drawIndex);
                continue;
            }

            VkDescriptorSet ds = sprite.descriptorSet;   // font atlas — correct!
            if (ds == VK_NULL_HANDLE) {
                if (DEBUG)
                    printf("[SKIP] Sprite %u has NULL descriptor (font atlas missing?)\n", drawIndex);
                continue;
            }


            if (sprite.target == SpriteTarget::Offscreen) {
                if (DEBUG)
                    printf("[OFFSCREEN FOUND] Sprite %u alive=%d visible=%d\n", drawIndex, sprite.alive, vk_state.spriteVisible[drawIndex]);
            }


            // Push constants, draw, etc. (your existing code)
            // ...
            vkCmdBindDescriptorSets(
                cmd,
                VK_PIPELINE_BIND_POINT_GRAPHICS,
                vk_state.offscreenPipelineLayout,
                0, 1, &ds, 0, nullptr
            );

            PushConstants2D pc{};
            pc.rectPx[0] = sprite.rectPx.x / rt.width;
            pc.rectPx[1] = sprite.rectPx.y / rt.height;
            pc.rectPx[2] = sprite.rectPx.w / rt.width;
            pc.rectPx[3] = sprite.rectPx.h / rt.height;

            pc.uv[0] = sprite.uv.x;
            pc.uv[1] = sprite.uv.y;
            pc.uv[2] = sprite.uv.z;
            pc.uv[3] = sprite.uv.w;

            pc.screenPx[0] = 1.0f;
            pc.screenPx[1] = 1.0f;

            auto color = sprite.color;

            pc.color[0] = color.Normalize(color.r);
            pc.color[1] = color.Normalize(color.g);
            pc.color[2] = color.Normalize(color.b);
            pc.color[3] = color.Normalize(color.a);

            vkCmdPushConstants(cmd, vk_state.offscreenPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushConstants2D), &pc);


            if (DEBUG)
                printf("Drawing offscreen sprite: rectPx = %.1f,%.1f %.1fx%.1f, uv=%.3f,%.3f,%.3f,%.3f, tint=%.2f,%.2f,%.2f,%.2f, sizeof pc: %llu\n",
                       pc.rectPx[0], pc.rectPx[1], pc.rectPx[2], pc.rectPx[3],
                       pc.uv[0], pc.uv[1], pc.uv[2], pc.uv[3],
                       pc.color[0], pc.color[1], pc.color[2], pc.color[3],
                       sizeof(pc));

            vkCmdDraw(cmd, 6, 1, 0, 0);
            drawnCount++;
            if (DEBUG)
                printf("[RT DRAW] Drew sprite %u (sheet %u) into RT %u\n", drawIndex, sprite.sheetIndex, targetIndex);
        }

        if (DEBUG)
            printf("[RT RENDER] Finished RT %u - drew %d sprites\n", targetIndex, drawnCount);

        vkCmdEndRenderPass(cmd);

        // Transition back to shader-readable (already in your code, keep it)
        VkImageMemoryBarrier barrier{};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = rt.image;
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

        vkCmdPipelineBarrier(
            cmd,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            0,
            0, nullptr,
            0, nullptr,
            1, &barrier
        );

        EndSingleTimeCommands(vk_state, cmd);
    }


    static void CreateRenderTargetImage(
        Graphics::VulkanState& vk,
        RenderTarget& rt,
        uint32_t width,
        uint32_t height)
    {
        rt.width = width;
        rt.height = height;

        VkImageCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = vk.swapFormat;
        info.extent = { width, height, 1 };
        info.mipLevels = 1;
        info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.tiling = VK_IMAGE_TILING_OPTIMAL;
        info.usage =
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
            VK_IMAGE_USAGE_SAMPLED_BIT;

        VK_CHECK(vkCreateImage(vk.device, &info, nullptr, &rt.image));

        VkMemoryRequirements memReq{};
        vkGetImageMemoryRequirements(vk.device, rt.image, &memReq);

        VkMemoryAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc.allocationSize = memReq.size;
        alloc.memoryTypeIndex =
            FindMemoryType(memReq.memoryTypeBits,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        VK_CHECK(vkAllocateMemory(vk.device, &alloc, nullptr, &rt.memory));
        vkBindImageMemory(vk.device, rt.image, rt.memory, 0);

        TransitionImageLayout(
            vk,
            rt.image,
            VK_IMAGE_LAYOUT_UNDEFINED,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
        );
    }




    static void CreateRenderTargetView(VulkanState& vk, RenderTarget& rt)
    {
        VkImageViewCreateInfo view{};
        view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view.image = rt.image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = vk.swapFormat;
        view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view.subresourceRange.levelCount = 1;
        view.subresourceRange.layerCount = 1;

        VK_CHECK(vkCreateImageView(vk.device, &view, nullptr, &rt.view));
    }



    static void CreateRenderTargetFramebuffer(
        VulkanState& vk,
        RenderTarget& rt)
    {
        VkFramebufferCreateInfo fb{};
        fb.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fb.renderPass = vk.offscreenRenderPass;
        fb.attachmentCount = 1;
        fb.pAttachments = &rt.view;
        fb.width = rt.width;
        fb.height = rt.height;
        fb.layers = 1;

        VK_CHECK(vkCreateFramebuffer(vk.device, &fb, nullptr, &rt.framebuffer));
    }




    static void AllocateRenderTargetDescriptor(
        VulkanState& vk,
        RenderTarget& rt)
    {
        VkDescriptorSetAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        alloc.descriptorPool = vk.descriptorPool;
        alloc.descriptorSetCount = 1;
        alloc.pSetLayouts = &vk.descriptorSetLayout;

        VK_CHECK(vkAllocateDescriptorSets(
            vk.device, &alloc, &rt.descriptorSet));
    }



    static void UpdateRenderTargetDescriptor(
        VulkanState& vk,
        RenderTarget& rt)
    {
        VkDescriptorImageInfo img{};
        img.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        img.imageView = rt.view;
        img.sampler = vk.spritesheets[0].sampler; // reuse sampler

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = rt.descriptorSet;
        write.dstBinding = 0;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.descriptorCount = 1;
        write.pImageInfo = &img;

        vkUpdateDescriptorSets(vk.device, 1, &write, 0, nullptr);
    }

    //////////////////////////////////////////////////////////////////////
    //
    //
    //              SHUTDOWN
    //
    //
    ////////////////////////////////////////////////////////////////////////


    export void Shutdown() {
        VulkanState& vk = vk_state;
        vkDeviceWaitIdle(vk.device);

        // Destroy textures
        for (auto& tex : vk.spritesheets) {
            vkDestroySampler(vk.device, tex.sampler, nullptr);
            vkDestroyImageView(vk.device, tex.view, nullptr);
            vkDestroyImage(vk.device, tex.image, nullptr);
            vkFreeMemory(vk.device, tex.memory, nullptr);
        }

        vkDestroyBuffer(vk.device, vk.vertexBuffer, nullptr);
        vkFreeMemory(vk.device, vk.vertexBufferMemory, nullptr);

        vkDestroyPipeline(vk.device, vk.pipeline, nullptr);
        vkDestroyPipelineLayout(vk.device, vk.pipelineLayout, nullptr);
        vkDestroyRenderPass(vk.device, vk.renderPass, nullptr);

        for (auto fb : vk.framebuffers) vkDestroyFramebuffer(vk.device, fb, nullptr);
        for (auto iv : vk.swapImageViews) vkDestroyImageView(vk.device, iv, nullptr);

        vkDestroyDescriptorPool(vk.device, vk.descriptorPool, nullptr);
        vkDestroyDescriptorSetLayout(vk.device, vk.descriptorSetLayout, nullptr);

        vkDestroyCommandPool(vk.device, vk.commandPool, nullptr);
        vkDestroySwapchainKHR(vk.device, vk.swapchain, nullptr);
        vkDestroyDevice(vk.device, nullptr);
        vkDestroySurfaceKHR(vk.instance, vk.surface, nullptr);
        vkDestroyInstance(vk.instance, nullptr);
    }
}




























