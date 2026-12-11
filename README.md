# Mocca

A compact real-time renderer built on Vulkan 1.3 and C++23. Mocca targets the modern path through the API: dynamic rendering, synchronization2 and buffer device address, with no render passes or framebuffer objects.

<p align="center">
  <img src="docs/dragon1.png" alt="Mocca rendering the dragon" width="48%">
  <img src="docs/spinning.gif" alt="Model spinning in the sandbox" width="46.6%">
</p>

The repository contains the engine (`Mocca`, a static library) and a test application (`Sandbox`) that loads a glTF model, shades it with a PBR pipeline and exposes lighting, camera and feature controls through ImGui.

## Features

**Core**
- Vulkan 1.3 with dynamic rendering, synchronization2 and buffer device address
- Two frames in flight, each with its own command pool, semaphores and descriptor allocator
- Swapchain recreation on resize, volk for function loading, SDL2 for windowing and input
- VMA for allocation, growable descriptor pools and a small sampler cache
- Validation layers enabled automatically in Debug builds

**Rendering**
- HDR draw target (`R16G16B16A16_SFLOAT`) with a reverse-Z `D32_SFLOAT` depth buffer
- Cook-Torrance PBR shading (GGX distribution, Smith geometry, Schlick Fresnel) with a directional light and ambient term; Reinhard tone mapping and sRGB encoding happen in the mesh fragment shader
- Base color and metallic-roughness textures, with mipmaps generated on load
- Separate opaque and transparent pipelines
- Per-object bounding-box frustum culling on the CPU, opaque draws sorted by material and index buffer to reduce state changes, transparent draws sorted back to front
- Compute-shader backgrounds (gradient and procedural star field)

**Scene and assets**
- glTF / GLB loading through fastgltf, including materials and textures
- Node-based scene graph with a free-fly camera
- Pluggable `RenderFeature` system: each pass is a self-contained unit that can be added to the renderer and toggled at runtime

## Architecture

```
Mocca/src/
  core/          types, input, timer, events, VK_CHECK
  platform/      window; context/ (instance, devices, VMA); presentation/ (surface, swapchain)
  resource/      asset manager, uploader, material and mesh types; vulkan/ (buffers, images, descriptors, samplers)
  renderer/      renderer, frame manager, global uniforms, ImGui; pipelines/
  scene/         scene, nodes, camera and controller
  application/   base Application class
Sandbox/src/     sample app; experiments/ holds the render features
shaders/         GLSL sources, compiled to SPIR-V at build time
assets/          glTF models loaded by the sandbox
```

An application subclasses `Application`, loads content in `onInit()`, updates state in `onTick()` and draws UI in `onImgui()`. Anything that records GPU work derives from `RenderFeature` and is registered with `renderer->pushFeature(...)`. The features in `Sandbox/src/experiments/` (background compute, triangle, mesh, ImGui) serve as reference implementations.

### Frame structure

Each frame, all enabled **compute** features run first, writing into the draw image. All enabled **graphics** features then record into a single dynamic-rendering pass on top of it. Finally the draw image is blitted to the swapchain. Within each group, features run in the order they were pushed, so register `ImguiFeature` last so the UI draws over everything else.

## Building

**Requirements**
- C++23 compiler with `<print>` support (developed with MSVC, VS 2022 17.7 or newer)
- CMake 3.23+ and Ninja
- [Vulkan SDK](https://vulkan.lunarg.com/) with `VULKAN_SDK` set (needed for `glslangValidator` and the validation layers)
- A GPU and driver with Vulkan 1.3 support

SDL2, GLM and fastgltf are fetched by CMake on first configure. ImGui, volk, stb and VMA are vendored in `Mocca/vendor`.

```bash
git clone https://github.com/Jukamapi/Mocca.git
cd Mocca

cmake --preset ninja-debug
cmake --build --preset build-debug
```

Use `ninja-release` and `build-release` for an optimized build. Shaders are compiled as part of the build.

> [!NOTE] 
> Developed and tested on Windows with MSVC. The Ninja presets expect the compiler to be on your `PATH`, so run the commands from an "x64 Native Tools Command Prompt for VS" (or configure through Visual Studio / VS Code with the CMake Tools extension).

## Running

The executable is written to `out/build/<preset>/Sandbox/`:

```bash
out/build/ninja-release/Sandbox/sandbox
```

The sandbox loads its model from the `assets/` folder, so place a `.glb` or `.gltf` file there and load it by name in `SandboxApp::onInit()`.

The ImGui window has tabs for stats (FPS, frame time, a model rotation toggle), lighting (ambient and sun), camera position, per-feature toggles, and background effect settings.

## Controls

| Input | Action |
| --- | --- |
| Right mouse button + drag | Look |
| `W` `A` `S` `D` | Move |
| `Space` / `Ctrl` | Up / down |
| `Esc` | Quit |

## Roadmap

- Normal, occlusion and emissive map support in the PBR shader
- GPU-driven culling in a compute pass with `vkCmdDrawIndexedIndirect`
- Multiple and punctual lights
- Pipeline cache persistence
- Review of barrier and semaphore placement
- Namespaces and further documentation

## Credits

- Learned Vulkan 1.3 through [vkguide.dev](https://vkguide.dev). Mocca's layered architecture, RenderFeature system and scene code are my own design.
- 
## License

Mocca is released under the [MIT License](LICENSE).