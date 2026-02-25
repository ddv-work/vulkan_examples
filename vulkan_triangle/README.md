## Build

### Windows

Using MinGW:

- Download Vulkan SDK from following link: <https://vulkan.lunarg.com/sdk/home>;
- Get SDL2 archive from github release: <https://github.com/libsdl-org/SDL/releases>; 
- Run commands from project root to build program:

```shell
mkdir build
cd build
cmake -S .. -DSDL2_DIR=<path_to_sdl2_root> -G "MinGW Makefiles"
cmake --build .
```

### Linux

Using Debian based distribution:

- Run apt for getting following packages:

```sh
sudo apt install libvulkan-dev vulkan-tools libsdl2-dev
```

- Run following commands from project root to build program:

```sh
mkdir build && cd build
cmake -S ..
cmake --build .
```