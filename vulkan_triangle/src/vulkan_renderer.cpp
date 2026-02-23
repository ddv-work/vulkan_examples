#include "vulkan_renderer.hpp"

#include <SDL2/SDL_vulkan.h>

#include <iostream>
#include <bitset>
#include <algorithm>
#include <iterator>
#include <set>
#include <fstream>

void VulkanRenderer::sdlInit() {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Vulkan_LoadLibrary(nullptr);
    window = SDL_CreateWindow(
        "Vulkan renderer",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        extent.width,
        extent.height,
        SDL_WINDOW_SHOWN | SDL_WINDOW_VULKAN
        );
    if (!window) {
        throw std::runtime_error("cannot init SDL window");
    }

    uint32_t count = 0;
    SDL_Vulkan_GetInstanceExtensions(window, &count, nullptr);
    if (count == 0) {
        throw std::runtime_error("cannot get SDL extensions");
    }
    sdlExtensions.resize(count);
    SDL_Vulkan_GetInstanceExtensions(window, &count, sdlExtensions.data());

    std::cout << "List of SDL extensions:\n";
    for (const auto& extension: sdlExtensions) {
        std::cout << "- " << extension << "\n";
    }
}

void VulkanRenderer::createInstance() {
    VkInstanceCreateInfo info = {};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.enabledLayerCount = 0;
    info.enabledExtensionCount = sdlExtensions.size();
    info.ppEnabledExtensionNames = sdlExtensions.data();

    VkResult result = vkCreateInstance(&info, nullptr, &instance);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("not create vulkan instance");
    } else {
        std::cout << "Vulkan instance is created\n";
    }
}

void VulkanRenderer::getExtensions() {
    uint32_t count = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
    extensions.resize(count);
    vkEnumerateInstanceExtensionProperties(nullptr, &count, extensions.data());

    std::cout << "List of available extensions:\n";
    for (const auto& extension: extensions) {
        std::cout << "- " << extension.extensionName << "\n";
    }
}

void VulkanRenderer::getPhysicalDevices() {
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    physicalDevices.resize(count);
    vkEnumeratePhysicalDevices(instance, &count, physicalDevices.data());

    std::cout << "List of available physical devices:\n";
    VkPhysicalDeviceProperties deviceProperties;
    for (const auto& physicalDevice: physicalDevices) {
        vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);
        std::cout << "- " << deviceProperties.deviceName << "\n";
    }
}

void VulkanRenderer::selectFirstPhysicalDeviceTypeGPU() {
    VkPhysicalDeviceProperties deviceProperties;
    for (const auto& physicalDevice: physicalDevices) {
        vkGetPhysicalDeviceProperties(physicalDevice, &deviceProperties);
        if (
            deviceProperties.deviceType
                == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU
            || deviceProperties.deviceType
                   == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU
            || deviceProperties.deviceType
                   == VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU
        ) {
            selectedPhysicalDevice = physicalDevice;
        }
    }

    if (selectedPhysicalDevice == VK_NULL_HANDLE) {
        throw std::runtime_error("no available GPU devices");
    }
}

void VulkanRenderer::createSurface() {
    SDL_bool result = SDL_Vulkan_CreateSurface(window, instance, &surface);
    if (result != SDL_TRUE) {
        throw std::runtime_error("cannot create vulkan surface");
    } else {
        std::cout << "Create vulkan surface\n";
    }
}

void VulkanRenderer::getQueueFamiliesFromDevice(VkPhysicalDevice device) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
    if (count == 0) {
        throw std::runtime_error("device not available queue families");
    }
    queueFamilies.resize(count);
    vkGetPhysicalDeviceQueueFamilyProperties(
        device,
        &count,
        queueFamilies.data()
    );

    std::cout << "List of queue families:\n";
    for (int i = 0; i < queueFamilies.size(); i++) {
        const VkQueueFamilyProperties& family = queueFamilies[i];
        std::cout << "- Queue family number " << (i + 1) << "\n";
        std::cout << "  * Queue count: " << family.queueCount << "\n";
        std::cout << "  * Queue flags: 0b"
                  << std::bitset<8>{family.queueFlags} << "\n";
    }
}

void VulkanRenderer::selectQueueFamilyIndices() {
    VkBool32 graphicSupport = false;
    VkBool32 presentSupport = false;
    for (int i = 0; i < queueFamilies.size(); i++) {
        if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            graphicSupport = true;
            graphicIdx = i;
        }

        vkGetPhysicalDeviceSurfaceSupportKHR(
            selectedPhysicalDevice, i, surface, &presentSupport);
        if (presentSupport) {
            presentIdx = i;
        }

        if (graphicSupport && presentSupport) { break; }
    }

    if (!graphicIdx.has_value()) {
        throw std::runtime_error("no available graphics queue");
    }
    if (!presentIdx.has_value()) {
        throw std::runtime_error("no available present queue");
    }
}

void VulkanRenderer::createLogicalDevice() {
    // If queues indecies not compare create individual infos
    std::vector<VkDeviceQueueCreateInfo> queueInfos{};
    std::set<uint32_t> queuesSet = { graphicIdx.value(), presentIdx.value() };

    float priority = 1.f;
    for (uint32_t indivQueue: queuesSet) {
        VkDeviceQueueCreateInfo queueInfo = {};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = indivQueue;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;

        queueInfos.push_back(queueInfo);
    }

    VkDeviceCreateInfo deviceInfo = {};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = queueInfos.size();
    deviceInfo.pQueueCreateInfos = queueInfos.data();
    deviceInfo.enabledExtensionCount = requiredExtensions.size();
    deviceInfo.ppEnabledExtensionNames = requiredExtensions.data();

    VkResult result = vkCreateDevice(
        selectedPhysicalDevice,
        &deviceInfo,
        nullptr,
        &logicalDevice
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("not create logical device");
    } else {
        std::cout << "Logical device is created\n";
    }
}

void VulkanRenderer::getDeviceQueues() {
    vkGetDeviceQueue(logicalDevice, graphicIdx.value(), 0, &graphicsQueue);
    if (graphicsQueue == VK_NULL_HANDLE) {
        throw std::runtime_error("cannot get graphics queue");
    } else {
        std::cout << "Get graphics queue\n";
    }

    vkGetDeviceQueue(logicalDevice, presentIdx.value(), 0, &presentQueue);
    if (presentQueue == VK_NULL_HANDLE) {
        throw std::runtime_error("cannot get present queue");
    } else {
        std::cout << "Get present queue\n";
    }
}

void VulkanRenderer::checkRequiredExtensions() {
    // Get available extensions
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(
        selectedPhysicalDevice,
        nullptr,
        &count,
        nullptr
    );
    std::vector<VkExtensionProperties> deviceExtensionsProperties(count);
    vkEnumerateDeviceExtensionProperties(
        selectedPhysicalDevice,
        nullptr,
        &count,
        deviceExtensionsProperties.data()
    );

    std::cout << "List of device available extensions:\n";
    for (const VkExtensionProperties& prop: deviceExtensionsProperties) {
        std::cout << "- " << prop.extensionName << "\n";
    }

    std::set<const char*> availableExtensions{};
    std::transform(
        deviceExtensionsProperties.begin(),
        deviceExtensionsProperties.end(),
        std::inserter(availableExtensions, availableExtensions.begin()),
        [] (const VkExtensionProperties& extensionProperty) -> const char* {
            return extensionProperty.extensionName;
        }
    );

    // Check required extensions
    std::set<const char*> requiredExtensionsSet(
        requiredExtensions.begin(),
        requiredExtensions.end()
    );
    std::set<const char*> remainingRequired{};
    std::set_difference(
        requiredExtensionsSet.begin(),
        requiredExtensionsSet.end(),
        availableExtensions.begin(),
        availableExtensions.end(),
        std::inserter(remainingRequired, remainingRequired.begin()),
        [] (const char* ext1, const char* ext2) -> bool {
            return strcmp(ext1, ext2) == 0 ? true : false;
        }
    );

    std::cout << "List of remaining required extensions:\n";
    for (const char* ext: remainingRequired) {
        std::cout << "- " << ext << "\n";
    }

    if (remainingRequired.empty()) {
        std::cout << "All required extensions exists\n";
    } else {
        throw std::runtime_error("not all extensions are supported");
    }
}

void VulkanRenderer::getSwapchainSupport() {
    VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
        selectedPhysicalDevice,
        surface,
        &capabilities
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("cannot get surface capabitilies");
    }

    uint32_t formatsCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(
        selectedPhysicalDevice,
        surface,
        &formatsCount,
        nullptr
    );
    if (formatsCount == 0) {
        throw std::runtime_error("cannot get device surface formats");
    }
    formats.resize(formatsCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(
        selectedPhysicalDevice,
        surface,
        &formatsCount,
        formats.data()
    );


    uint32_t presentModesCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        selectedPhysicalDevice,
        surface,
        &presentModesCount,
        nullptr
    );
    if (presentModesCount == 0) {
        throw std::runtime_error("cannot get device surface present modes");
    }
    presentModes.resize(presentModesCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        selectedPhysicalDevice,
        surface,
        &presentModesCount,
        presentModes.data()
    );
}

void VulkanRenderer::createSwapchain() {
    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = surface;
    info.minImageCount = capabilities.minImageCount + 1;
    info.imageFormat = formats[0].format;
    info.imageColorSpace = formats[0].colorSpace;
    info.imageExtent = extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.preTransform = capabilities.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = presentModes[0];
    info.clipped = VK_TRUE;
    info.oldSwapchain = VK_NULL_HANDLE;

    uint32_t queueIndices[] { graphicIdx.value(), presentIdx.value() };
    if (graphicIdx.value() != presentIdx.value()) {
        info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = 2;
        info.pQueueFamilyIndices = queueIndices;
    } else {
        info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    VkResult result = vkCreateSwapchainKHR(
        logicalDevice,
        &info,
        nullptr,
        &swapchain
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("cannot create swapchain");
    } else {
        std::cout << "Create swapchain\n";
    }
}

void VulkanRenderer::getSwapchainImages() {
    uint32_t count = 0;
    vkGetSwapchainImagesKHR(logicalDevice, swapchain, &count, nullptr);
    if (count == 0) {
        throw std::runtime_error("cannot get images from swapchain");
    }
    swapchainImages.resize(count);
    vkGetSwapchainImagesKHR(
        logicalDevice,
        swapchain,
        &count,
        swapchainImages.data()
    );
}

void VulkanRenderer::createSwapchainImageViews() {
    swapchainImageViews.resize(swapchainImages.size());
    std::fill(
        swapchainImageViews.begin(),
        swapchainImageViews.end(),
        VK_NULL_HANDLE
    );
    for (int i = 0; i < swapchainImages.size(); i++) {
        VkImageViewCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        info.image = swapchainImages[i];
        info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        info.format = formats[0].format;

        info.components = {
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY,
            VK_COMPONENT_SWIZZLE_IDENTITY
        };

        info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        info.subresourceRange.baseMipLevel = 0;
        info.subresourceRange.baseArrayLayer = 0;
        info.subresourceRange.levelCount = 1;
        info.subresourceRange.layerCount = 1;

        VkResult result = vkCreateImageView(
            logicalDevice,
            &info,
            nullptr,
            &swapchainImageViews[i]
        );
        if (result != VK_SUCCESS) {
            throw std::runtime_error("cannot create image view");
        } else {
            std::cout << "Create image view " << i + 1 << "\n";
        }
    }
}

void VulkanRenderer::createRenderPass() {
    VkAttachmentDescription att{};
    att.format = formats[0].format;
    att.samples = VK_SAMPLE_COUNT_1_BIT;
    att.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    att.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    att.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    att.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    att.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    att.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference attRef{};
    attRef.attachment = 0;
    attRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &attRef;

    VkRenderPassCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = 1;
    info.pAttachments = &att;
    info.subpassCount = 1;
    info.pSubpasses = &subpass;

    VkResult result = vkCreateRenderPass(
        logicalDevice,
        &info,
        nullptr,
        &renderPass
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("cannot create render pass");
    } else {
        std::cout << "Create render pass\n";
    }
}

std::vector<char> VulkanRenderer::readShader(const std::string& shaderPath) {
    std::ifstream file(shaderPath, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("cannot open file " + shaderPath);
    }

    size_t size = static_cast<size_t>(file.tellg());
    std::vector<char> buf(size);

    file.seekg(0);
    file.read(buf.data(), size);

    file.close();
    return buf;
}

VkShaderModule VulkanRenderer::createShaderMudule(
    const std::vector<char>& code
) {
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = code.size();
    info.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule module;
    VkResult result = vkCreateShaderModule(
        logicalDevice,
        &info,
        nullptr,
        &module
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("cannot create shader module");
    }

    return module;
}

void VulkanRenderer::createPipeline() {
    // Shader stages configuration
    std::vector<char> vertCode = readShader("shaders/shader.vert.spv");
    std::vector<char> fragCode = readShader("shaders/shader.frag.spv");

    VkShaderModule vertModule = createShaderMudule(vertCode);
    VkShaderModule fragModule = createShaderMudule(fragCode);

    VkPipelineShaderStageCreateInfo vertInfo{};
    vertInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertInfo.module = vertModule;
    vertInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragInfo{};
    fragInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragInfo.module = fragModule;
    fragInfo.pName = "main";

    VkPipelineShaderStageCreateInfo stages[] = { vertInfo, fragInfo };

    // Vertex input state configuration
    VkPipelineVertexInputStateCreateInfo inVertInfo{};
    inVertInfo.sType
        = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    inVertInfo.vertexAttributeDescriptionCount = 0;
    inVertInfo.vertexBindingDescriptionCount = 0;
    inVertInfo.pVertexAttributeDescriptions = nullptr;
    inVertInfo.pVertexBindingDescriptions = nullptr;

    // Input assembly state configuration
    VkPipelineInputAssemblyStateCreateInfo inAsmInfo{};
    inAsmInfo.sType
        = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inAsmInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    inAsmInfo.primitiveRestartEnable = VK_FALSE;

    // Dynamic state configuration
    std::vector<VkDynamicState> dynamicStates = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    VkPipelineDynamicStateCreateInfo dynamicInfo{};
    dynamicInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicInfo.dynamicStateCount
        = static_cast<uint32_t>(dynamicStates.size());
    dynamicInfo.pDynamicStates = dynamicStates.data();

    // Viewport configuration
    VkViewport viewport{};
    viewport.x = .0f;
    viewport.y = .0f;
    viewport.width = static_cast<float>(extent.width);
    viewport.height = static_cast<float>(extent.height);
    viewport.minDepth = 0.f;
    viewport.maxDepth = 1.f;

    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = extent;

    VkPipelineViewportStateCreateInfo viewportInfo{};
    viewportInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportInfo.viewportCount = 1;
    viewportInfo.scissorCount = 1;
    viewportInfo.pViewports = &viewport;
    viewportInfo.pScissors = &scissor;

    // Rasterization configuration
    VkPipelineRasterizationStateCreateInfo rastInfo{};
    rastInfo.sType
        = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rastInfo.depthClampEnable = VK_FALSE;
    rastInfo.rasterizerDiscardEnable = VK_FALSE;
    rastInfo.polygonMode = VK_POLYGON_MODE_FILL;
    rastInfo.lineWidth = 1.f;
    rastInfo.cullMode = VK_CULL_MODE_BACK_BIT;
    rastInfo.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rastInfo.depthBiasEnable = VK_FALSE;

    // Multisample configuration
    VkPipelineMultisampleStateCreateInfo multisampInfo{};
    multisampInfo.sType
        = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampInfo.sampleShadingEnable = VK_FALSE;
    multisampInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // Blend configuration
    VkPipelineColorBlendAttachmentState blendAttInfo{};
    blendAttInfo.blendEnable = VK_FALSE;
    blendAttInfo.colorWriteMask
        = VK_COLOR_COMPONENT_R_BIT
        | VK_COLOR_COMPONENT_G_BIT
        | VK_COLOR_COMPONENT_B_BIT
        | VK_COLOR_COMPONENT_A_BIT;

    VkPipelineColorBlendStateCreateInfo blendStateInfo{};
    blendStateInfo.sType
        = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blendStateInfo.logicOpEnable = VK_FALSE;
    blendStateInfo.logicOp = VK_LOGIC_OP_COPY;
    blendStateInfo.attachmentCount = 1;
    blendStateInfo.pAttachments = &blendAttInfo;

    // Create pipeline layout
    VkPipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;

    if (vkCreatePipelineLayout(
            logicalDevice,
            &layoutInfo,
            nullptr,
            &pipelineLayout
        ) != VK_SUCCESS
    ) {
        throw std::runtime_error("cannot create pipeline layout");
    } else {
        std::cout << "Create pipeline layout\n";
    }

    // Create graphics pipeline
    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &inVertInfo;
    pipelineInfo.pInputAssemblyState = &inAsmInfo;
    pipelineInfo.pViewportState = &viewportInfo;
    pipelineInfo.pRasterizationState = &rastInfo;
    pipelineInfo.pMultisampleState = &multisampInfo;
    pipelineInfo.pColorBlendState = &blendStateInfo;
    pipelineInfo.pDynamicState = &dynamicInfo;
    pipelineInfo.layout = pipelineLayout;
    pipelineInfo.renderPass = renderPass;
    pipelineInfo.subpass = 0;

    VkResult result = vkCreateGraphicsPipelines(
        logicalDevice,
        VK_NULL_HANDLE,
        1,
        &pipelineInfo,
        nullptr,
        &pipeline
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("cannot create pipeline");
    } else {
        std::cout << "Create pipeline\n";
    }

    vkDestroyShaderModule(logicalDevice, vertModule, nullptr);
    vkDestroyShaderModule(logicalDevice, fragModule, nullptr);
}

void VulkanRenderer::createFramebuffer() {
    framebuffers.resize(swapchainImageViews.size());
    std::fill(
        framebuffers.begin(),
        framebuffers.end(),
        VK_NULL_HANDLE
    );

    for (int i = 0; i < framebuffers.size(); i++) {
    VkFramebufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        info.renderPass = renderPass;
        info.attachmentCount = 1;
        info.pAttachments = &swapchainImageViews[i];
        info.width = extent.width;
        info.height = extent.height;
        info.layers = 1;

        VkResult result = vkCreateFramebuffer(
            logicalDevice,
            &info,
            nullptr,
            &framebuffers[i]
        );
        if (result != VK_SUCCESS) {
            throw std::runtime_error("cannot create framebuffer");
        } else {
            std::cout << "Create framebuffer " << i + 1 << "\n";
        }
    }
}

void VulkanRenderer::createCommandPool() {
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    info.queueFamilyIndex = graphicIdx.value();

    VkResult result = vkCreateCommandPool(
        logicalDevice,
        &info,
        nullptr,
        &commandPool
    );
    if (result != VK_SUCCESS) {
        throw std::runtime_error("cannot create command pool");
    } else {
        std::cout << "Create command pool\n";
    }
}

void VulkanRenderer::createCommandBuffer() {
    VkCommandBufferAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    info.commandPool = commandPool;
    info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    info.commandBufferCount = 1;

    VkResult result
        = vkAllocateCommandBuffers(logicalDevice, &info, &commandBuffer);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("cannot create command buffer");
    } else {
        std::cout << "Create command buffer\n";
    }
}

void VulkanRenderer::createSyncObjects() {
    // Create semaphores
    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    if (vkCreateSemaphore(
            logicalDevice,
            &semaphoreInfo,
            nullptr,
            &renderReady
        ) != VK_SUCCESS
    ) {
        throw std::runtime_error("cannot create render ready semaphore");
    } else {
        std::cout << "Create render ready semaphore\n";
    }
    if (vkCreateSemaphore(
            logicalDevice,
            &semaphoreInfo,
            nullptr,
            &showReady
            ) != VK_SUCCESS
        ) {
        throw std::runtime_error("cannot create show ready semaphore");
    } else {
        std::cout << "Create show ready semaphore\n";
    }

    // Create fence
    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    VkResult result
        = vkCreateFence(logicalDevice, &fenceInfo, nullptr, &fence);
    if (result != VK_SUCCESS) {
        throw std::runtime_error("cannot create fence");
    } else {
        std::cout << "Create fence\n";
    }
}

void VulkanRenderer::setCommandBuffer(uint32_t imgIdx) {
    // Begin command buffer
    VkCommandBufferBeginInfo comBufInfo{};
    comBufInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &comBufInfo) != VK_SUCCESS) {
        throw std::runtime_error("cannot begin command buffer");
    }

    // Begin render pass
    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = renderPass;
    renderPassInfo.framebuffer = framebuffers[imgIdx];
    renderPassInfo.renderArea.offset = { 0, 0 };
    renderPassInfo.renderArea.extent = extent;
    renderPassInfo.clearValueCount = 1;
    VkClearValue clearColor = {{{.0f, .0f, 0.f, 1.f}}};
    renderPassInfo.pClearValues = &clearColor;

    vkCmdBeginRenderPass(
        commandBuffer,
        &renderPassInfo,
        VK_SUBPASS_CONTENTS_INLINE
    );
    vkCmdBindPipeline(
        commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        pipeline
    );

    // Set viewport
    VkViewport viewport{};
    viewport.x = 0.f;
    viewport.y = 0.f;
    viewport.width = static_cast<float>(extent.width);
    viewport.height = static_cast<float>(extent.height);
    viewport.minDepth = 0.f;
    viewport.maxDepth = 1.f;

    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    // Set scissor
    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = extent;

    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    // Draw
    vkCmdDraw(commandBuffer, 3, 1, 0, 0);

    // End render pass
    vkCmdEndRenderPass(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
        throw std::runtime_error("cannot set command buffer");
    }
}

void VulkanRenderer::drawFrame() {
    // Wait and reset fence
    if (vkWaitForFences(logicalDevice, 1, &fence, VK_TRUE, UINT64_MAX)
        != VK_SUCCESS
    ) {
        throw std::runtime_error("cannot wait for fence");
    }
    if (vkResetFences(logicalDevice, 1, &fence) != VK_SUCCESS) {
        std::runtime_error("cannot reset fence");
    }

    // Get current image index from swapchain
    uint32_t imageIndex;
    if (vkAcquireNextImageKHR(
            logicalDevice,
            swapchain,
            UINT64_MAX,
            renderReady,
            VK_NULL_HANDLE,
            &imageIndex
        ) != VK_SUCCESS
    ) {
        std::runtime_error("cannot get next image from swapchain");
    }

    // Reset and set command buffer
    if (vkResetCommandBuffer(commandBuffer, 0) != VK_SUCCESS) {
        throw std::runtime_error("cannot reset command buffer");
    }
    setCommandBuffer(imageIndex);

    // Send command buffer in queue
    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &renderReady;

    VkPipelineStageFlags waitStages[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    };
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &showReady;

    if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, fence) != VK_SUCCESS) {
        throw std::runtime_error("cannot queue submit");
    }

    // Show image
    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchain;
    presentInfo.pWaitSemaphores = &showReady;
    presentInfo.pImageIndices = &imageIndex;

    if (vkQueuePresentKHR(presentQueue, &presentInfo) != VK_SUCCESS) {
        std::runtime_error("cannot show image");
    }
}

void VulkanRenderer::init() {
    // Init SDL
    sdlInit();

    // Create instance
    createInstance();

    // Get extensions
    getExtensions();

    // Get physical Device
    getPhysicalDevices();
    selectFirstPhysicalDeviceTypeGPU();

    // Create surface
    createSurface();

    // Get queue families
    getQueueFamiliesFromDevice(selectedPhysicalDevice);
    selectQueueFamilyIndices();

    // Crate logical device
    createLogicalDevice();

    // Get device queue
    getDeviceQueues();

    // Create swapchain, get images and create views
    checkRequiredExtensions();
    getSwapchainSupport();
    createSwapchain();
    getSwapchainImages();
    createSwapchainImageViews();

    // Create render pass
    createRenderPass();

    // Create pipeline
    createPipeline();

    // Create framebuffer
    createFramebuffer();

    // Craete command pool
    createCommandPool();

    // Create command buffer
    createCommandBuffer();

    // Create synchronization objects (semaphores and fence)
    createSyncObjects();
}

void VulkanRenderer::loop() {
    bool isRunning = true;
    SDL_Event event;
    while (isRunning) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                isRunning = false;
            }
        }
        drawFrame();
    }
}

void VulkanRenderer::free() {
    // Free vulkan
    std::cout << "Free vulkan resources\n";
    if (fence != VK_NULL_HANDLE) {
        vkDestroyFence(logicalDevice, fence, nullptr);
    }
    if (renderReady != VK_NULL_HANDLE) {
        vkDestroySemaphore(logicalDevice, renderReady, nullptr);
    }
    if (showReady != VK_NULL_HANDLE) {
        vkDestroySemaphore(logicalDevice, showReady, nullptr);
    }
    if (commandPool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(logicalDevice, commandPool, nullptr);
    }
    for (const auto& framebuffer: framebuffers) {
        if (framebuffer != VK_NULL_HANDLE) {
            vkDestroyFramebuffer(logicalDevice, framebuffer, nullptr);
        }
    }
    if (pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(logicalDevice, pipeline, nullptr);
    }
    if (pipelineLayout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(logicalDevice, pipelineLayout, nullptr);
    }
    if (renderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(logicalDevice, renderPass, nullptr);
    }
    for (const auto& imageView: swapchainImageViews) {
        if (imageView != VK_NULL_HANDLE) {
            vkDestroyImageView(logicalDevice, imageView, nullptr);
        }
    }
    if (swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(logicalDevice, swapchain, nullptr);
    }
    if (logicalDevice != VK_NULL_HANDLE) {
        vkDestroyDevice(logicalDevice, nullptr);
    }
    if (surface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(instance, surface, nullptr);
    }
    if (instance != VK_NULL_HANDLE) {
        vkDestroyInstance(instance, nullptr);
    }

    // Free SDL
    std::cout << "Free SDL\n";
    SDL_DestroyWindow(window);
    SDL_Vulkan_UnloadLibrary();
    SDL_Quit();
}
