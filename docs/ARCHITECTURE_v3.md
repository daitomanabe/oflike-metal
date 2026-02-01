# oflike-metal Architecture v3

**Version**: 3.5.0
**Last Updated**: 2026-02-01
**Status**: Active

---

## 1. Project Overview

### 1.1 Directory Structure

```
oflike-metal/
├── src/                          # Framework source code
│   ├── core/                     # Core framework (Context, AppBase, EventDispatcher)
│   ├── render/                   # Rendering abstraction
│   │   ├── metal/               # Metal implementation
│   │   └── *.h                  # DrawList, DrawCommand, RenderTypes
│   ├── platform/                 # Platform integration
│   │   ├── swiftui/             # SwiftUI views, MetalView
│   │   └── bridge/              # Swift-C++ bridge
│   ├── math/                     # Math utilities (simd wrappers)
│   └── oflike/                   # openFrameworks compatible API
│       ├── 3d/                   # ofCamera, ofEasyCam, of3dPrimitives
│       ├── graphics/             # ofGraphics, ofPath, ofPolyline
│       ├── image/                # ofImage, ofPixels, ofTexture
│       ├── lighting/             # ofLight, ofMaterial
│       ├── math/                 # ofVec2f, ofVec3f, ofMatrix4x4
│       ├── types/                # ofColor, ofRectangle, ofParameter
│       ├── utils/                # ofUtils, ofFileUtils
│       ├── video/                # ofVideoPlayer, ofVideoGrabber
│       ├── sound/                # ofSoundPlayer
│       ├── events/               # ofEvents
│       └── addons/               # Addon implementations
│           ├── ofxOsc/           # OSC communication
│           ├── ofxGui/           # GUI (SwiftUI based)
│           ├── ofxXmlSettings/   # XML settings (pugixml)
│           ├── ofxSvg/           # SVG loader (nanosvg)
│           ├── ofxNetwork/       # TCP/UDP networking
│           ├── ofxOpenCv/        # Computer vision (Vision.framework)
│           └── apple_native/     # Apple-specific addons
│               ├── ofxSharp/     # 3D Gaussian Splatting
│               └── ofxNeuralEngine/  # Core ML integration
│
├── shaders/                      # Metal shader files
│   ├── Basic2D.metal
│   ├── Basic3D.metal
│   ├── BlendModes.metal
│   └── Lighting.metal
│
├── build/                        # Build output (static libraries)
│   ├── liboflike-metal.a
│   └── third_party/
│       ├── libtess2.a
│       ├── liboscpack.a
│       └── libpugixml.a
│
├── third_party/                  # Third-party source code
│   ├── tess2/                    # Polygon tessellation
│   ├── oscpack/                  # OSC protocol
│   ├── pugixml/                  # XML parser
│   ├── nanosvg/                  # SVG parser (header-only)
│   └── utf8/                     # UTF-8 utilities
│
├── examples/                     # Example applications
│   ├── 01_basics/
│   ├── 02_shapes/
│   ├── ...
│   └── 26_neural_classify/
│
├── tools/                        # Development tools
│   ├── ProjectWizard/
│   └── project_generator/
│
└── docs/                         # Documentation
    ├── ARCHITECTURE.md           # Full architecture document
    └── ARCHITECTURE_v3.md        # This file
```

---

## 2. Build System

### 2.1 XcodeGen

The project uses **XcodeGen** to generate Xcode projects from YAML configuration files.

**Installation:**
```bash
brew install xcodegen
```

**Generate project:**
```bash
cd examples/01_basics
xcodegen generate
```

### 2.2 project.yml Structure

Each example has a `project.yml` file that defines the Xcode project:

```yaml
name: 01_basics                       # Project name
options:
  bundleIdPrefix: com.oflike.examples
  deploymentTarget:
    macOS: "13.0"                     # Minimum macOS version

targets:
  01_basics:                          # Target name
    type: application
    platform: macOS
    sources:
      - src                           # Source files
      - ../../shaders/Basic2D.metal   # Shared shaders
      - ../../shaders/Basic3D.metal
      - ../../shaders/BlendModes.metal
      - ../../shaders/Lighting.metal
      - path: resources
        type: folder
        buildPhase: resources

    settings:
      PRODUCT_BUNDLE_IDENTIFIER: com.oflike.examples.basics
      INFOPLIST_FILE: resources/Info.plist

      # Output to bin/ folder (openFrameworks style)
      CONFIGURATION_BUILD_DIR: "$(PROJECT_DIR)/bin"
      SYMROOT: "$(PROJECT_DIR)/bin"

      SWIFT_VERSION: "5.9"
      CLANG_CXX_LANGUAGE_STANDARD: "c++20"
      CLANG_CXX_LIBRARY: "libc++"

      # Bridge header for Swift-C++ interop
      SWIFT_OBJC_BRIDGING_HEADER: "$(PROJECT_DIR)/../../src/platform/bridge/oflike-metal-Bridging-Header.h"

      # Include paths
      HEADER_SEARCH_PATHS:
        - "$(PROJECT_DIR)/../../src"

      # Library paths
      LIBRARY_SEARCH_PATHS:
        - "$(PROJECT_DIR)/../../build"
        - "$(PROJECT_DIR)/../../build/third_party"

      # Link libraries
      OTHER_LDFLAGS:
        - "-loflike-metal"
        - "-ltess2"
        - "-loscpack"
        - "-lpugixml"

    dependencies:
      - sdk: Cocoa.framework
      - sdk: Metal.framework
      - sdk: MetalKit.framework
      - sdk: QuartzCore.framework
      - sdk: CoreGraphics.framework
      - sdk: CoreText.framework
      - sdk: ImageIO.framework
      - sdk: Accelerate.framework
      - sdk: AVFoundation.framework
      - sdk: CoreMedia.framework
      - sdk: CoreVideo.framework
```

### 2.3 Build Output

Build artifacts are output to the `bin/` folder in each example directory (openFrameworks style):

```
examples/01_basics/
├── bin/                              # Build output
│   ├── 01_basics.app                # Application bundle
│   ├── 01_basics.build/             # Intermediate files
│   └── 01_basics.swiftmodule/
├── src/                              # Source files
│   ├── App.swift                     # SwiftUI entry point
│   ├── MetalView.swift               # Metal view
│   ├── BasicApp.h                    # C++ app header
│   ├── BasicApp.mm                   # C++ app implementation
│   └── PerformanceMonitor.swift
├── resources/
│   └── Info.plist
├── project.yml                       # XcodeGen configuration
└── 01_basics.xcodeproj/             # Generated Xcode project
```

---

## 3. Example Structure

### 3.1 SwiftUI Entry Point (App.swift)

```swift
import SwiftUI

@main
struct BasicApp: App {
    var body: some Scene {
        WindowGroup {
            MetalView()
                .frame(minWidth: 800, minHeight: 600)
        }
        .windowStyle(.titleBar)
    }
}
```

### 3.2 MetalView.swift

The `MetalView` provides:
- MTKView integration
- Mouse/keyboard event handling
- Frame rate display
- Connection to C++ app via SwiftBridge

### 3.3 C++ Application (XXXApp.h / XXXApp.mm)

```cpp
// BasicApp.h
#pragma once
#include "oflike/ofApp.h"

class BasicApp : public oflike::ofApp {
public:
    void setup() override;
    void update() override;
    void draw() override;

    void mousePressed(int x, int y, int button) override;
    void keyPressed(int key) override;
};
```

```objc
// BasicApp.mm
#include "BasicApp.h"
#include "oflike/graphics/ofGraphics.h"

void BasicApp::setup() {
    ofSetBackgroundColor(40, 40, 40);
}

void BasicApp::update() {
    // Update logic
}

void BasicApp::draw() {
    ofSetColor(255, 100, 100);
    ofDrawCircle(ofGetWidth() / 2, ofGetHeight() / 2, 100);
}
```

---

## 4. Framework Libraries

### 4.1 Static Libraries

The framework is compiled into static libraries:

| Library | Description | Location |
|---------|-------------|----------|
| `liboflike-metal.a` | Main framework | `build/` |
| `libtess2.a` | Polygon tessellation | `build/third_party/` |
| `liboscpack.a` | OSC protocol | `build/third_party/` |
| `libpugixml.a` | XML parser | `build/third_party/` |

### 4.2 Building the Framework

```bash
cd /path/to/oflike-metal
mkdir -p build && cd build
cmake ..
make -j8
```

---

## 5. Examples

### 5.1 Example List

| # | Name | Description | Status |
|---|------|-------------|--------|
| 01 | basics | Basic drawing | Compiles |
| 02 | shapes | 2D shapes | Compiles |
| 03 | color | Color manipulation | Compiles |
| 04 | image | Image loading/drawing | Compiles |
| 05 | typography | Text rendering | Compiles |
| 06 | 3d_primitives | 3D shapes | Compiles |
| 07 | camera | Camera control | Compiles |
| 08 | lighting | Lighting system | Compiles |
| 09 | mesh | Mesh rendering | Compiles |
| 10 | fbo | Framebuffer objects | Compiles |
| 11 | events | Mouse/keyboard events | Compiles |
| 12 | easycam | Interactive camera | Compiles |
| 13 | osc_sender | OSC message sending | Compiles |
| 14 | osc_receiver | OSC message receiving | Compiles |
| 15 | gui_basic | Basic GUI | Compiles |
| 16 | gui_groups | GUI parameter groups | Compiles |
| 16 | xml_settings | XML settings | Compiles |
| 17 | svg_loader | SVG file loading | Compiles |
| 17 | tcp_client | TCP client | Compiles |
| 18 | tcp_server | TCP server | Compiles |
| 19 | osc_parameter_sync | OSC parameter sync | Compiles |
| 19 | udp_sender | UDP sender | Compiles |
| 20 | udp_receiver | UDP receiver | Compiles |
| 21 | face_detection | Vision.framework | Compiles |
| 22 | sharp_basic | 3DGS basics (stub) | Compiles |
| 23 | sharp_scene | 3DGS scene (stub) | Compiles |
| 24 | sharp_video_export | 3DGS video (stub) | Compiles |
| 25 | sharp_realtime_camera | 3DGS camera (stub) | Compiles |
| 26 | neural_classify | Core ML (stub) | Compiles |

**Note:** Examples compile successfully but have NOT been runtime tested. Some implementations are stubs.

### 5.2 Building an Example

```bash
cd examples/01_basics

# Generate Xcode project (if not already generated)
xcodegen generate

# Build with xcodebuild
xcodebuild -project 01_basics.xcodeproj -scheme 01_basics -configuration Debug build

# Output will be in bin/01_basics.app
```

---

## 6. Addons

### 6.1 Core Addons (oF Compatible)

| Addon | Purpose | Implementation |
|-------|---------|----------------|
| `ofxOsc` | OSC communication | oscpack library |
| `ofxGui` | GUI (stub) | SwiftUI (planned) |
| `ofxXmlSettings` | XML settings | pugixml |
| `ofxSvg` | SVG loading | nanosvg + Core Graphics |
| `ofxNetwork` | TCP/UDP | POSIX sockets |
| `ofxOpenCv` | Computer vision | Vision.framework |

### 6.2 Apple Native Addons

| Addon | Purpose | Implementation |
|-------|---------|----------------|
| `ofxSharp` | 3D Gaussian Splatting | Core ML + Metal (stub) |
| `ofxNeuralEngine` | ML inference | Core ML (stub) |

### 6.3 Addon Location

```
src/oflike/addons/
├── ofxOsc/
│   ├── ofxOscSender.h/.cpp
│   ├── ofxOscReceiver.h/.cpp
│   ├── ofxOscMessage.h/.cpp
│   ├── ofxOscBundle.h
│   └── ofxOscParameterSync.h/.cpp
├── ofxGui/
│   └── ofxGui.h
├── ofxXmlSettings/
│   └── ofxXmlSettings.h
├── ofxSvg/
│   ├── ofxSvg.h
│   └── ofxSvg.cpp
├── ofxNetwork/
│   ├── ofxTcpClient.h/.cpp
│   ├── ofxTcpServer.h/.cpp
│   └── ofxUdpManager.h/.cpp
├── ofxOpenCv/
│   ├── ofxOpenCv.h
│   └── ofxOpenCv.mm
└── apple_native/
    ├── ofxSharp/
    │   ├── ofxSharp.h
    │   ├── SharpGaussian.h
    │   ├── SharpGaussianCloud.h
    │   ├── SharpScene.h
    │   ├── SharpCameraPath.h
    │   └── SharpVideoExporter.h
    └── ofxNeuralEngine/
        └── ofxNeuralEngine.h
```

---

## 7. Dependencies

### 7.1 Required Frameworks

| Framework | Purpose | Min Version |
|-----------|---------|-------------|
| Metal | GPU rendering | macOS 13.0 |
| MetalKit | MTKView, texture loader | macOS 13.0 |
| SwiftUI | Window, UI, events | macOS 13.0 |
| Cocoa | macOS app support | macOS 13.0 |
| QuartzCore | Animation, layers | macOS 13.0 |
| CoreGraphics | 2D graphics | macOS 13.0 |
| CoreText | Font rendering | macOS 13.0 |
| ImageIO | Image I/O | macOS 13.0 |
| Accelerate | SIMD, image processing | macOS 13.0 |
| AVFoundation | Audio/video | macOS 13.0 |
| CoreMedia | Media timing | macOS 13.0 |
| CoreVideo | Video processing | macOS 13.0 |
| CoreML | ML inference | macOS 13.0 |
| Vision | Computer vision | macOS 13.0 |

### 7.2 Third-Party Libraries

| Library | Purpose | License |
|---------|---------|---------|
| tess2 | Polygon tessellation | SGI FSL B |
| oscpack | OSC protocol | MIT |
| pugixml | XML parsing | MIT |
| nanosvg | SVG parsing | Zlib |
| utf8-cpp | UTF-8 utilities | Boost |

---

## 8. Build Configuration

### 8.1 Compiler Settings

| Setting | Value |
|---------|-------|
| C++ Standard | C++20 |
| C++ Library | libc++ |
| Swift Version | 5.9 |
| Metal Language | Metal 3.1 |
| Deployment Target | macOS 13.0 |

### 8.2 Code Signing

Examples are configured without code signing for development:

```yaml
settings:
  ENABLE_HARDENED_RUNTIME: NO
  CODE_SIGNING_ALLOWED: NO
  CODE_SIGNING_REQUIRED: NO
  CODE_SIGN_IDENTITY: ""
```

---

## 9. Creating a New Example

### 9.1 Directory Structure

```bash
mkdir -p examples/XX_myexample/{src,resources}
```

### 9.2 Required Files

1. **project.yml** - XcodeGen configuration
2. **src/App.swift** - SwiftUI entry point
3. **src/MetalView.swift** - Metal view (copy from existing example)
4. **src/PerformanceMonitor.swift** - Performance display (copy)
5. **src/MyExampleApp.h** - C++ app header
6. **src/MyExampleApp.mm** - C++ app implementation
7. **resources/Info.plist** - App info (copy and modify)

### 9.3 Generate and Build

```bash
cd examples/XX_myexample
xcodegen generate
xcodebuild -project myexample.xcodeproj -scheme myexample -configuration Debug build
```

---

## 10. Stub Implementations

Some addons are implemented as stubs that compile but return mock data:

### 10.1 ofxSharp (3D Gaussian Splatting)

- `Sharp::Gaussian` - Gaussian splat data structure
- `Sharp::GaussianCloud` - Collection of Gaussians
- `Sharp::SharpScene` - Scene management
- `Sharp::SharpCameraPath` - Camera animation
- `Sharp::VideoExporter` - Video export

These stubs allow example code to compile while actual implementations are pending.

### 10.2 ofxNeuralEngine (Core ML)

- `NeuralEngine::ImageClassifier` - Image classification stub
- `NeuralEngine::ClassificationResult` - Classification result

---

## 11. Change Log

| Date | Version | Changes |
|------|---------|---------|
| 2026-02-01 | 3.5.0 | Added examples 13-26, addon stubs, bin/ output |
| 2026-01-25 | 3.4.0 | SwiftUI single entry, ofMain removed |
| 2026-01-25 | 3.3.0 | Coordinate system documentation |
| 2026-01-23 | 3.0.0 | Apple Native Addons design |

---

## Appendix A: Quick Reference

### Build Commands

```bash
# Build framework
cd build && cmake .. && make -j8

# Generate Xcode project for example
cd examples/01_basics && xcodegen generate

# Build example
xcodebuild -project 01_basics.xcodeproj -scheme 01_basics build

# Clean build
xcodebuild -project 01_basics.xcodeproj -scheme 01_basics clean build
```

### File Extensions

| Extension | Purpose |
|-----------|---------|
| `.h` | C++ header (pure C++) |
| `.cpp` | C++ implementation |
| `.mm` | Objective-C++ (Metal/Apple frameworks) |
| `.swift` | Swift (SwiftUI, MetalView) |
| `.metal` | Metal shaders |
| `.yml` | XcodeGen configuration |

---

## Appendix B: Troubleshooting

### Build to DerivedData instead of bin/

After modifying `project.yml`, delete the `.xcodeproj` and regenerate:

```bash
rm -rf *.xcodeproj
xcodegen generate
```

### Missing Headers

Check `HEADER_SEARCH_PATHS` in project.yml:

```yaml
HEADER_SEARCH_PATHS:
  - "$(PROJECT_DIR)/../../src"
```

### Linker Errors

Check `LIBRARY_SEARCH_PATHS` and `OTHER_LDFLAGS`:

```yaml
LIBRARY_SEARCH_PATHS:
  - "$(PROJECT_DIR)/../../build"
  - "$(PROJECT_DIR)/../../build/third_party"
OTHER_LDFLAGS:
  - "-loflike-metal"
  - "-ltess2"
  - "-loscpack"
  - "-lpugixml"
```
