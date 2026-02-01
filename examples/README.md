# oflike-metal Examples

openFrameworks-like API examples for Metal/SwiftUI.

## Build & Run

```bash
cd examples/01_basics
xcodegen generate
xcodebuild -scheme 01_basics build
open bin/01_basics.app
```

## Examples List

### Core Graphics (01-06)

| # | Name | Description |
|---|------|-------------|
| 01 | basics | Basic drawing, background color, frame rate |
| 02 | shapes | Rectangles, circles, triangles, paths |
| 03 | color | RGB/HSB colors, gradients, alpha blending |
| 04 | image | Image loading, drawing, manipulation |
| 05 | typography | TrueType fonts, text rendering |
| 06 | 3d_primitives | Box, sphere, cone, cylinder |

### 3D & Camera (07-12)

| # | Name | Description |
|---|------|-------------|
| 07 | camera | ofCamera basics, perspective/orthographic |
| 08 | lighting | ofLight types (point, directional, spot) |
| 09 | mesh | ofMesh vertex/index buffers |
| 10 | fbo | Frame buffer objects, offscreen rendering |
| 11 | events | Mouse, keyboard, touch events |
| 12 | easycam | ofEasyCam interactive 3D navigation |

### Network & Communication (13-20)

| # | Name | Description |
|---|------|-------------|
| 13 | osc_sender | OSC message sending |
| 14 | osc_receiver | OSC message receiving |
| 15 | gui_basic | ofxGui basic controls |
| 16 | gui_groups | ofxGui grouped parameters |
| 16 | xml_settings | ofxXmlSettings load/save |
| 17 | svg_loader | ofxSvg vector graphics |
| 17 | tcp_client | TCP client connection |
| 18 | tcp_server | TCP server hosting |
| 19 | osc_parameter_sync | OSC parameter synchronization |
| 19 | udp_sender | UDP packet sending |
| 20 | udp_receiver | UDP packet receiving |

### Apple Native Features (21-26)

| # | Name | Description |
|---|------|-------------|
| 21 | face_detection | Vision framework face detection |
| 22 | sharp_basic | 3D Gaussian Splatting basics |
| 23 | sharp_scene | Sharp scene management |
| 24 | sharp_video_export | Sharp video export |
| 25 | sharp_realtime_camera | Sharp with camera input |
| 26 | neural_classify | Neural Engine image classification |

### Advanced Rendering (28-36)

| # | Name | Description |
|---|------|-------------|
| 28 | vbo_mesh | VBO-based mesh rendering |
| 29 | graphics_primitives | Advanced graphics primitives |
| 30 | image_handling | Image processing pipeline |
| 31 | math_operations | Vector/Matrix/Quaternion math |
| 32 | lighting_systems | Advanced lighting techniques |
| 33 | phase1_features | Node, Camera, FBO, Shader |
| 34 | phase2_rendering | VBO, Texture, Light, Material |
| 35 | phase3_media | Video, Audio, ImageFilter |
| 36 | phase4_advanced | 3D Primitives, Sound |

### Validation

| Name | Description |
|------|-------------|
| validation_swiftui | SwiftUI integration test |
| validation_performance | Performance benchmarks |

## Directory Structure

```
examples/
├── 01_basics/
│   ├── project.yml      # XcodeGen config
│   ├── src/
│   │   ├── App.swift    # SwiftUI entry point
│   │   ├── MetalView.swift
│   │   ├── BasicApp.h   # C++ app header
│   │   └── BasicApp.mm  # C++ app implementation
│   ├── resources/
│   │   └── Info.plist
│   └── bin/             # Build output (gitignored)
│       └── 01_basics.app
```

## Requirements

- macOS 13.0+
- Xcode 15.0+
- XcodeGen (`brew install xcodegen`)
- oflike-metal framework built (`cd .. && ./run_build.sh`)

## Notes

- Examples 22-26 require Apple Silicon for Neural Engine features
- Sharp examples (22-25) are stubs - full 3DGS implementation pending
- Network examples (13-20) require appropriate ports to be available
