# Yet Another Renderer - Architecture Overview

The rendering architecture is designed in a way where the engine is designed in layers. The inner layer is the
`graphics/` layer, it includes wrappers and abstraction over the raw Vulkan objects. The next layer is the `voxels/`
layer, which is mainly containing all the relevant parts to the voxel rendering itself. The outer most layer is the
`app/` layer which connects the other two layers together to create an application that renders a dense grid of voxels.
The dependency structure is strictly one way: `graphics -> voxels -> app`.

The ownership model is straightforward. Vulkan objects have a RAII owner wrapper and the lifetimes are expressed by the
member order in the class. On construction, classes copy the Vulkan resources they need to their own handles (mostly
from a `const Device&`). They all follow the implicit rule that dependents never outlive the `Device` itself.

