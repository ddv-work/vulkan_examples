#ifndef _VULKAN_RENDERER_HPP_
#define _VULKAN_RENDERER_HPP_

#include <vulkan/vulkan.h>
#include <SDL2/SDL.h>

#include <vector>
#include <optional>
#include <string>

class VulkanRenderer {
// Inner fields
private:
    // Instance
    VkInstance instance = VK_NULL_HANDLE;

    // Extensions
    std::vector<const char*> sdlExtensions = {};
    std::vector<VkExtensionProperties> extensions = {};
    std::vector<const char*> requiredExtensions {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

    // Physical devices
    std::vector<VkPhysicalDevice> physicalDevices = {};
    VkPhysicalDevice selectedPhysicalDevice = VK_NULL_HANDLE;

    // Queues
    std::vector<VkQueueFamilyProperties> queueFamilies = {};
    std::optional<uint32_t> graphicIdx = std::nullopt;
    std::optional<uint32_t> presentIdx = std::nullopt;
    VkDevice logicalDevice = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;

    // Surface
    VkSurfaceKHR surface = VK_NULL_HANDLE;    
    VkSurfaceCapabilitiesKHR capabilities = {};
    std::vector<VkSurfaceFormatKHR> formats = {};
    std::vector<VkPresentModeKHR> presentModes = {};

    VkExtent2D extent = { 640, 480 };

    // Swapchain
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    std::vector<VkImage> swapchainImages = {};
    std::vector<VkImageView> swapchainImageViews = {};

    // Pipeline
    VkRenderPass renderPass = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;

    std::vector<VkFramebuffer> framebuffers = {};
    VkCommandPool commandPool = VK_NULL_HANDLE;
    VkCommandBuffer commandBuffer = VK_NULL_HANDLE;

    // Synchronization objects
    VkSemaphore renderReady = VK_NULL_HANDLE;
    VkSemaphore showReady = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;

    SDL_Window* window = nullptr;

// Inner methods
private:
    void sdlInit();

    void createInstance();

    void getExtensions();

    void getPhysicalDevices();
    void selectFirstPhysicalDeviceTypeGPU();

    void createSurface();

    void getQueueFamiliesFromDevice(VkPhysicalDevice device);
    void selectQueueFamilyIndices();

    void createLogicalDevice();

    void getDeviceQueues();

    void checkRequiredExtensions();
    void getSwapchainSupport();
    void createSwapchain();
    void getSwapchainImages();
    void createSwapchainImageViews();

    void createRenderPass();

    static std::vector<char> readShader(const std::string& shaderPath);
    VkShaderModule createShaderMudule(const std::vector<char>& code);
    void createPipeline();

    void createFramebuffer();
    void createCommandPool();
    void createCommandBuffer();
    void createSyncObjects();

    // Functions working in draw loop
    void setCommandBuffer(uint32_t imgIdx);
    void drawFrame();

// External methods
public:
    void init();
    void loop();
    void free();
};

#endif // _VULKAN_RENDERER_HPP_
