# Yet Another Renderer - Architecture Overview

## Layers

| Directory | Responsibility | May depend on |
| -         | -              | -             |
| `app/`    | Main loop, frame pacing, test scene, wiring | everything in `engine/` |
| `engine/voxels/` | Voxel data and the voxel render pass | `graphics/`, `scene/` |
| `engine/scene` | Camera and camera control | `input/` |
| `engine/input` | Keyboard and mouse state | `graphics/window` |
| `engine/graphics` | Window and Vulkan wrappers | `utility/` |
| `engine/utility` | Generic owning handles | Vulkan, VMA |


Dependencies only point downwards in this table. `FatalFailure.hpp` and `VulkanCheck.hpp` may be used anywhere.

## Ownership and Lifetimes

- Vulkan objects are owned by RAII types: dedicated classes, `UniqueHandle` (device objects) or `VmaUniqueHandle` (VMA allocations).
- Member declaration order expresses lifetimes: a member may only depend on members declared above it. In `Application`
    this gives `Window`, `Instance`, `Surface`, `Device`, `Swapchain` , and then renderer and frames.
- Classes take wrappers by `const&` in the constructor and store the raw handles they need. `VoxelRenderer` instead
    keeps a `const Device*`, because it creates resources after construction.
- Nothing may outlive the `Device`. `Device` must not be moved from while something points to it.
- The owner waits for the device to be idle before destroying or replacing resources that the GPU may be waiting for.

## A Frame

1. Wait fpr this frame's fence.
2. Acquire a swapchain image (signals `imageAvailable`).
3. Record
    - compute: ray march into the output image (`R8G8B8A8_UNORM`, linear color)
    - transfer: blit the image to the swapchain image (converts to sRGB)
    - transition the swapchain iamge to `PRESENT_SRC`
4. Submit: wait on `imageAvailable` at the transfer stage, signal the image's `renderFinished` semaphore and the frame fence.
5. Present.

There are two frames in flight (`FrameContext`). `renderFinished` semaphores belong to swapchain images, not the frames.

The output image is shared by all frames in flight. Barriers in `VoxelRenderer::render(...)` keep one frame's compute
write from overlapping the previous frame's blit.

## Resize

An out-of-date or suboptimal swapchain, or a framebuffer resize, leads to: wait while minimized, wait for the device to be
idle, recreate the swapchain, resize the renderer's output image and rewrite the descriptors. `VoxelRenderer::resize(...)`
requires an idle device.

## Shader Interface

| Binding | Content | Format |
| -       | -       | -      |
| 0       | output image | `rgba8` storage image |
| 1       | voxel grid | `r8ui` 3D storage image |
| 2       | palette | uniform buffer with 256 `vec4` |


Push constants: camera position and basis, `tan(fovY / 2)` and aspect ratio. The C++ struct in `VoxelRenderer.cpp` and
the GLSL block must be kept in sync by hand.

World space is measured in voxels: the grid spans `0` to `dimension` on each axis. Voxel value `0` is empty; any other
valuye is a palette index.

## Error Handling

- `fatal(...)`: unrecoverable conditions, in all builds. It exits without running destructors of local objects.
- `chk(...)`: checks Vulkan results and programming errors. It only reports when `YAR_DEBUG` is set.

## Current Limitations

- One dense grid, uploaded once at start-up.
- One graphics and present queue; uploads block until the queue is idle.
- No depth or G-buffer output, no shadows, no temporal accumulation.

