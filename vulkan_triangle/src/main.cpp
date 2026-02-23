#include "vulkan_renderer.hpp"

#include <iostream>

int main()
{
    VulkanRenderer vulkanRenderer;

    try {
        vulkanRenderer.init();
        vulkanRenderer.loop();
    } catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }

    vulkanRenderer.free();
    return 0;
}
