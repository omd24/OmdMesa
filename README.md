# OmdMesa
Experiments with Mesa's vulkan drivers: tracing and modifying Lavapipe, radv and turnip

## Requirements

- Windows 11 with hardware virtualization enabled (needed by WSL 2)
- About 10 GB of free disk space for Ubuntu, the build tools and Mesa
- No specific GPU: Lavapipe runs on the CPU

Optional, for building the app natively on Windows as a comparison:

- Visual Studio with the "Desktop development with C++" workload
- [Vulkan SDK](https://vulkan.lunarg.com/)

Tested with Ubuntu 26.04, Mesa 26.3.3, LLVM 21.1.8 and GCC 15.2.

## Initial setup on Windows

### 1. Install WSL and Ubuntu

In Command Prompt:

```bat
wsl --install -d Ubuntu-26.04
```

- Restart Windows when prompted
- `wsl -l -v` should list `Ubuntu-26.04` with version `2`

All remaining setup commands run in Ubuntu, opened with `wsl -d Ubuntu-26.04`.

### 2. Update Ubuntu and install the build tools

```bash
sudo apt update && sudo apt upgrade -y
sudo apt install -y git build-essential pkg-config gdb meson ninja-build flex bison \
    glslang-tools spirv-tools python3-mako python3-yaml python3-packaging llvm-dev \
    libdrm-dev libelf-dev libexpat1-dev libzstd-dev zlib1g-dev libudev-dev \
    libvulkan-dev vulkan-tools vulkan-validationlayers
```

### 3. Download the Mesa source

Mesa is kept in the Linux file system, outside this repository. Building it under `/mnt/` is much slower.

```bash
mkdir -p ~/src && cd ~/src
git clone --depth 1 --branch mesa-26.3.3 https://gitlab.freedesktop.org/mesa/mesa.git
cd mesa
```

### 4. Build Lavapipe

This is a debug build of Lavapipe only, without OpenGL or window system support. It is installed to `~/mesa-install`, so the drivers that ship with Ubuntu are not replaced.

```bash
meson setup build -Dprefix=$HOME/mesa-install -Dbuildtype=debug \
    -Dvulkan-drivers=swrast -Dgallium-drivers=llvmpipe -Dplatforms= \
    -Dopengl=false -Dglx=disabled -Degl=disabled -Dgbm=disabled
meson install -C build
```

After changing Mesa's source, only `meson install -C build` needs to be repeated.

### 5. Verify the driver

```bash
VK_DRIVER_FILES=$HOME/mesa-install/share/vulkan/icd.d/lvp_icd.x86_64.json vulkaninfo --summary
```

The device should be `llvmpipe` with `driverVersion = 26.3.3`.

`VK_DRIVER_FILES` tells the Vulkan loader which driver to load. Without it, the loader uses the drivers that ship with Ubuntu.

## Usage

### device_info

Lists the Vulkan devices with their type, API version and memory heaps.

Build and run in Ubuntu, from the root of this repository (a Windows folder such as `D:\OmdMesa` is `/mnt/d/OmdMesa` in Ubuntu):

```bash
mkdir -p build
g++ -g -Wall app/device_info.cpp -o build/device_info -lvulkan
VK_DRIVER_FILES=$HOME/mesa-install/share/vulkan/icd.d/lvp_icd.x86_64.json build/device_info
```

Example output:

```text
Device: llvmpipe (LLVM 21.1.8, 256 bits)
  Type:  4
  API:   1.4.363
  Heap 0: 47005 MB (device local)
```

Type `4` is `VK_PHYSICAL_DEVICE_TYPE_CPU`. The heap size depends on the memory available to WSL.

### Debugging into the driver

```bash
VK_DRIVER_FILES=$HOME/mesa-install/share/vulkan/icd.d/lvp_icd.x86_64.json gdb build/device_info
```

At the `(gdb)` prompt:

```text
break lvp_enumerate_physical_devices
run
bt
```

The breakpoint has to be made pending, because the driver is only loaded once the app runs. `bt` prints the call stack from the app, through the Vulkan loader, into Lavapipe.

### Building on Windows (optional)

Obviously the same app can be built natively to list the devices of the installed Windows drivers. In a Visual Studio developer command prompt, from the root of this repository:

```bat
if not exist build mkdir build
cl /nologo app\device_info.cpp /Fe:build\device_info.exe /Fo:build\ /I"%VULKAN_SDK%\Include" /link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib
build\device_info.exe
```
