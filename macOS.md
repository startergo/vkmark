# vkmark on macOS with MoltenVK

This fork adds native **macOS Metal window system** support to vkmark, enabling Vulkan benchmarking on Apple Silicon through MoltenVK.

## Features

- Native **Cocoa/Metal** window system for macOS
- Uses **VK_EXT_metal_surface** for Vulkan rendering via MoltenVK
- Supports Apple Silicon (M1/M2/M3/M4) GPUs
- All standard vkmark benchmark scenes work

## Quick Start

```bash
# Build (requires Homebrew with Vulkan/MoltenVK)
meson setup build --prefix=$PWD/build-out -Dxcb=false -Dwayland=false -Dkms=false
ninja -C build install

# Run benchmarks
DYLD_LIBRARY_PATH="/opt/homebrew/lib:$DYLD_LIBRARY_PATH" \
./build-out/bin/vkmark \
--winsys-dir build-out/lib/vkmark \
--present-mode fifo \
-b clear:duration=5 -b cube:duration=5 -b texture:duration=5
```

## Requirements

- macOS 11+ (Big Sur or later)
- Apple Silicon GPU (M1/M2/M3/M4) or Apple Metal GPU
- Vulkan SDK with MoltenVK support
  - Homebrew: `molten-vk`, `vulkan-headers`, `vulkan-loader`
  - Or ANGLE with Vulkan support
- Dependencies: `meson`, `ninja`, `glm`, `assimp`

## Building

```bash
# Install dependencies
brew install meson ninja glm assimp molten-vk vulkan-headers vulkan-loader

# Clone and build
git clone https://github.com/startergo/vkmark.git
cd vkmark
meson setup build --prefix=$PWD/build-out -Dxcb=false -Dwayland=false -Dkms=false
ninja -C build install
```

## Usage

### Basic benchmark
```bash
DYLD_LIBRARY_PATH="/opt/homebrew/lib:$DYLD_LIBRARY_PATH" \
./build-out/bin/vkmark \
--winsys-dir build-out/lib/vkmark \
--present-mode fifo
```

### Custom benchmark
```bash
# Specific scenes with custom duration
./build-out/bin/vkmark \
--winsys-dir build-out/lib/vkmark \
--present-mode fifo \
-b clear:duration=10 \
-b cube:duration=10 \
-b texture:duration=10 \
-b vertex:duration=10
```

### Resolution options
```bash
# Fullscreen
./build-out/bin/vkmark \
--winsys-dir build-out/lib/vkmark \
--winsys-options fullscreen=true \
--present-mode fifo

# Custom resolution
./build-out/bin/vkmark \
--winsys-dir build-out/lib/vkmark \
--winsys-options size=1920x1080 \
--present-mode fifo
```

## Present Modes

MoltenVK supports these present modes:
- **fifo** (default) - VSync enabled, capped at display refresh rate
- **immediate** - No VSync, uncapped FPS (if supported)
- **mailbox** - Not supported on macOS
- **fiforelaxed** - Relaxed FIFO (may be supported)

## Sample Results (Apple M4 Pro)

```
GPU: Apple M4 Pro (Integrated)
VRAM: 16 GB

Scene                  FPS     Frame Time
--------------------------------------------------
clear                  ~5000   0.20 ms
cube                   ~120    8.3 ms
texture                ~120    8.3 ms
vertex                 ~120    8.3 ms
shading                ~120    8.3 ms
effect2d (blur)        ~120    8.3 ms
desktop                ~120    8.3 ms
```

*Note: FPS capped at display refresh rate (120Hz) with fifo present mode*

## Changes from Upstream

This fork adds macOS-specific files:

- `src/ws/metal_native_system.{h,cpp}` - Cocoa/Metal window implementation
- `src/ws/metal_window_system_plugin.cpp` - Window system plugin
- `src/ws/window_system_priority.h` - Added `VKMARK_METAL_WINDOW_SYSTEM_PRIORITY`
- `src/window_system_loader.cpp` - Added `.dylib` plugin loading support
- `src/meson.build` - Added macOS Metal plugin build configuration

## Troubleshooting

### "Failed to find usable window system"
Make sure you're pointing to the correct winsys-dir:
```bash
--winsys-dir build-out/lib/vkmark
```

### "Selected present mode Mailbox is not supported"
Use fifo or immediate present mode:
```bash
--present-mode fifo
```

### Low FPS capped at ~120
This is VSync (display refresh rate). Use immediate mode for uncapped benchmarks:
```bash
--present-mode immediate
```

## License

Same as upstream vkmark - LGPL 2.1+

## Credits

- Upstream: https://github.com/vkmark/vkmark
- MoltenVK: https://github.com/KhronosGroup/MoltenVK
- macOS port: @startergo
