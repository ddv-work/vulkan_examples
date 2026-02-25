cmake_minimum_required(VERSION 3.5)

project(vulkan_triangle LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Vulkan REQUIRED)
find_package(SDL2 REQUIRED)

# Compile shaders stage
add_subdirectory(shaders)

# Compile program stage
set(SRC
    "src/main.cpp"
    "src/vulkan_renderer.hpp"
    "src/vulkan_renderer.cpp"
)

add_executable(${PROJECT_NAME} ${SRC})
target_include_directories(${PROJECT_NAME} PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(${PROJECT_NAME} PRIVATE Vulkan::Vulkan ${SDL2_LIBRARIES})
add_dependencies(${PROJECT_NAME} shaders)

# Copy dll in directory near program
if(WIN32)
    configure_file("${SDL2_BINDIR}/SDL2.dll" ${CMAKE_CURRENT_BINARY_DIR} COPYONLY)
endif()