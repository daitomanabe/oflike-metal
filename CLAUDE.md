# CLAUDE.md - Project Guidelines for AI Assistants

## Critical Rendering Architecture

### Vertex Buffer Management in MetalRenderer

The rendering system uses a two-phase approach:

1. **executeDrawList()** - Uploads ALL vertex/index data to GPU buffers at offset 0 at the start of each frame
2. **executeDraw3D()** - Executes individual draw commands referencing data already in the buffer

**IMPORTANT**: Do NOT copy vertex data again in executeDraw3D. The data is already uploaded.

### 3D Draw Commands - Correct Implementation

#### Non-indexed Drawing (Lines, Points)
```objc
// Vertex buffer is set at offset 0
[currentEncoder setVertexBuffer:currentBuffer offset:0 atIndex:0];

// Use vertexOffset as vertexStart to reference correct vertices
[currentEncoder drawPrimitives:mtlPrimitive
                   vertexStart:cmd.vertexOffset  // NOT 0!
                   vertexCount:cmd.vertexCount];
```

#### Indexed Drawing (Triangles, Fill mode)
```objc
// Use baseVertex to offset vertex indices
[currentEncoder drawIndexedPrimitives:mtlPrimitive
                           indexCount:cmd.indexCount
                            indexType:MTLIndexTypeUInt32
                          indexBuffer:currentIndexBuffer
                    indexBufferOffset:indexBufferOffset
                        instanceCount:1
                           baseVertex:cmd.vertexOffset  // CRITICAL!
                         baseInstance:0];
```

**Why baseVertex is critical**: Indices are stored as local offsets (0, 1, 2, ...) but the actual vertices are at different positions in the buffer (e.g., 100, 101, 102, ...). `baseVertex` tells Metal to add this offset to all vertex indices.

### ofDrawLine - 2D vs 3D Versions

**CRITICAL**: The 2D and 3D versions of `ofDrawLine` MUST use different rendering paths:

#### 2D Version: `ofDrawLine(x1, y1, x2, y2)`
- Uses `Vertex2D` and `DrawCommand2D`
- Works WITHOUT a camera
- For UI, debug lines, 2D graphics

```cpp
// 2D version - uses 2D rendering path
render::Vertex2D vertices[2];
vertices[0] = render::Vertex2D(x1, y1, ...);
vertices[1] = render::Vertex2D(x2, y2, ...);
// ... create DrawCommand2D with transform matrix
```

#### 3D Version: `ofDrawLine(x1, y1, z1, x2, y2, z2)`
- Uses `Vertex3D` and `DrawCommand3D`
- REQUIRES a camera (`camera.begin()`/`camera.end()`)
- For 3D wireframes, axes, 3D debug visualization

```cpp
// 3D version - uses 3D rendering path with camera matrices
render::Vertex3D vertices[2];
vertices[0] = render::Vertex3D(x1, y1, z1, ...);
vertices[1] = render::Vertex3D(x2, y2, z2, ...);
// ... create DrawCommand3D with modelViewMatrix and projectionMatrix from Context
```

**DO NOT** make the 2D version call the 3D version with z=0. They must be separate implementations.

### ofPolyline::draw() - Auto 2D/3D Detection

`ofPolyline::draw()` must check if all z coordinates are 0 and use the appropriate rendering path:

```cpp
void ofPolyline::draw() const {
    // Check if this is a 2D polyline (all z coordinates are 0)
    bool is2D = true;
    for (const auto& v : vertices_) {
        if (v.z != 0.0f) {
            is2D = false;
            break;
        }
    }

    for (size_t i = 0; i < vertices_.size() - 1; ++i) {
        const ofVec3f& v1 = vertices_[i];
        const ofVec3f& v2 = vertices_[i + 1];
        if (is2D) {
            ofDrawLine(v1.x, v1.y, v2.x, v2.y);  // 2D path
        } else {
            ofDrawLine(v1.x, v1.y, v1.z, v2.x, v2.y, v2.z);  // 3D path
        }
    }
}
```

This affects `ofPath` stroke rendering since it uses `ofPolyline::draw()` internally.

## Wireframe Rendering

Wireframe mode (`ofNoFill()`) triggers primitives like `ofDrawBox` to call `ofDrawLine` for each edge instead of drawing triangles. This means:

1. Fill mode: Single DrawCommand3D with indexed triangles (24 vertices, 36 indices for a box)
2. Wireframe mode: 12 separate DrawCommand3D calls, each drawing a line (2 vertices, non-indexed)

Both modes must correctly handle:
- vertexOffset in draw calls
- View/projection matrix transforms
- Camera integration

## ofMesh Wireframe Rendering

### Problem with Simple Mode Change

**WRONG approach** - Simply changing primitive mode to LINES:
```cpp
// This does NOT work for indexed triangle meshes!
void ofMesh::drawWireframe() const {
    mode_ = OF_PRIMITIVE_LINES;  // WRONG!
    draw();
}
```

**Why it fails**: Triangle mesh indices are stored in groups of 3 (for triangles), but LINES mode expects groups of 2. This causes incorrect vertex connections.

### Correct Implementation

For triangle meshes, extract each triangle's edges and draw them as individual lines:

```cpp
void ofMesh::drawWireframe() const {
    if (mode_ == OF_PRIMITIVE_TRIANGLES) {
        if (hasIndices()) {
            // Indexed mesh: iterate through index triplets
            for (size_t i = 0; i + 2 < indices_.size(); i += 3) {
                uint32_t i0 = indices_[i];
                uint32_t i1 = indices_[i + 1];
                uint32_t i2 = indices_[i + 2];

                const ofVec3f& v0 = vertices_[i0];
                const ofVec3f& v1 = vertices_[i1];
                const ofVec3f& v2 = vertices_[i2];

                // Draw 3 edges of the triangle
                ofDrawLine(v0.x, v0.y, v0.z, v1.x, v1.y, v1.z);
                ofDrawLine(v1.x, v1.y, v1.z, v2.x, v2.y, v2.z);
                ofDrawLine(v2.x, v2.y, v2.z, v0.x, v0.y, v0.z);
            }
        } else {
            // Non-indexed: iterate through vertex triplets
            for (size_t i = 0; i + 2 < vertices_.size(); i += 3) {
                // ... same pattern with vertices_[i], vertices_[i+1], vertices_[i+2]
            }
        }
    }
}
```

### Mesh Normals - Face vs Vertex

**Face Normals** (for hard-edged objects like pyramids, boxes):
- Each triangle needs its own vertices with the face normal
- Non-indexed mesh: 3 vertices per triangle × number of triangles
- All 3 vertices of a triangle share the same normal (pointing outward from face)

```cpp
// Calculate face normal from cross product
ofVec3f calcNormal(const ofVec3f& v0, const ofVec3f& v1, const ofVec3f& v2) {
    ofVec3f edge1 = v1 - v0;
    ofVec3f edge2 = v2 - v0;
    ofVec3f normal = edge1.getCrossed(edge2);
    normal.normalize();
    return normal;
}

// Each triangle has its own 3 vertices with the same face normal
ofVec3f normal = calcNormal(v0, v1, v2);
mesh.addVertex(v0); mesh.addNormal(normal);
mesh.addVertex(v1); mesh.addNormal(normal);
mesh.addVertex(v2); mesh.addNormal(normal);
```

**Vertex Normals** (for smooth objects like spheres):
- Vertices can be shared between triangles
- Each vertex has an averaged normal
- Use indexed mesh for efficiency

### Mesh with Per-Vertex Colors and Lighting

When a mesh has per-vertex colors AND uses lighting:
- Material diffuse should be WHITE (255, 255, 255)
- The vertex color provides the actual color
- Material only controls lighting response (specular, shininess)

```cpp
// For meshes with per-vertex colors
material.setDiffuseColor(ofColor(255, 255, 255));  // White!
material.setAmbientColor(ofColor(100, 100, 100));  // Bright ambient
material.setSpecularColor(ofColor(255, 255, 255));
material.setShininess(64);
```

## Color Contamination Issue

**CRITICAL**: Vertex color multiplies with lighting/material result. If the last `ofSetColor()` call was not white, all subsequent lit primitives will be tinted.

### Problem Example
```cpp
drawAxes();  // Sets ofSetColor(0, 0, 255) for blue Z-axis last
// All primitives after this will be tinted blue!
redMaterial.begin();
ofDrawBox(...);  // Appears blue instead of red!
```

### Solution
Always call `ofSetColor(255, 255, 255)` before drawing lit primitives with materials:

```cpp
drawAxes();

// Reset color to white for lit primitives (vertex color multiplies lighting result)
ofSetColor(255, 255, 255);

// Now materials will show correct colors
redMaterial.begin();
ofDrawBox(...);  // Correctly appears red
redMaterial.end();
```

### Example Code Guidelines - Preventing Color Contamination

When creating examples that use lighting and materials, follow these patterns:

#### Pattern 1: Reset color at the start of scene drawing
```cpp
void MyApp::drawScene() {
    // ALWAYS reset color to white first when using materials
    ofSetColor(255, 255, 255);

    material1.begin();
    ofDrawSphere(...);
    material1.end();

    material2.begin();
    ofDrawBox(...);
    material2.end();
}
```

#### Pattern 2: Reset color after drawing colored elements
```cpp
void MyApp::draw() {
    camera.begin();

    drawAxes();           // Sets various colors (red, green, blue)
    ofSetColor(255);      // Reset after colored drawing!

    drawLitObjects();     // Materials will work correctly

    camera.end();

    drawUI();             // UI can use any colors freely
}
```

#### Pattern 3: Frame boundary awareness
```cpp
void MyApp::draw() {
    // Color from previous frame's drawUI() may still be active!
    // Always reset at the start of 3D scene drawing

    camera.begin();
    ofSetColor(255);      // Reset before any material usage

    material.begin();
    // ... draw lit objects
    material.end();

    camera.end();

    drawUI();  // This sets various colors, but we reset next frame
}
```

**IMPORTANT**: Color contamination persists across frames. A colored `ofDrawBitmapString()` in the UI can affect the next frame's material colors.

This applies to ALL examples that use:
- `ofEnableLighting()` with materials
- Any colored drawing (axes, debug lines, rainbow effects, etc.) before lit primitives
- UI drawing that occurs after 3D scene (affects next frame)

## UI Guidelines

### Keyboard Shortcuts Display

**REQUIRED**: All examples/apps with keyboard shortcuts MUST display them on screen.

```cpp
void drawDebugInfo() {
    ofSetColor(255, 255, 255);
    ofDrawBitmapString("Controls:", 20, 20);
    ofDrawBitmapString("  SPACE: Toggle rotation", 20, 34);
    ofDrawBitmapString("  W: Toggle wireframe", 20, 48);
    ofDrawBitmapString("  L: Toggle lighting", 20, 62);
    // ... list all shortcuts
}
```

Users should be able to see available controls without reading source code or documentation.

## Keyboard Handling

### Using OF_KEY Constants

**IMPORTANT**: Always use `OF_KEY_*` constants from `<oflike/events/ofEvents.h>` for special keys. Do NOT use raw macOS keyCodes.

```cpp
#include <oflike/events/ofEvents.h>

void MyApp::keyPressed(int key) {
    // CORRECT: Use OF_KEY constants
    if (key == OF_KEY_UP) { /* ... */ }
    if (key == OF_KEY_DOWN) { /* ... */ }
    if (key == OF_KEY_LEFT) { /* ... */ }
    if (key == OF_KEY_RIGHT) { /* ... */ }

    // WRONG: Do NOT use raw macOS keyCodes
    // if (key == 126) { /* UP - WRONG! */ }
    // if (key == 125) { /* DOWN - WRONG! */ }

    // Regular ASCII keys work directly
    if (key == 'l' || key == 'L') { /* ... */ }
    if (key == ' ') { /* Space */ }
    if (key == '1') { /* Number 1 */ }
}
```

### Available OF_KEY Constants

From `oflike/events/ofEvents.h`:
- Arrow keys: `OF_KEY_UP`, `OF_KEY_DOWN`, `OF_KEY_LEFT`, `OF_KEY_RIGHT`
- Function keys: `OF_KEY_F1` through `OF_KEY_F12`
- Special keys: `OF_KEY_RETURN`, `OF_KEY_ESC`, `OF_KEY_TAB`, `OF_KEY_BACKSPACE`, `OF_KEY_DEL`
- Navigation: `OF_KEY_PAGE_UP`, `OF_KEY_PAGE_DOWN`, `OF_KEY_HOME`, `OF_KEY_END`

### Key Mapping Architecture

The Swift bridge (`MetalView.swift`) maps macOS keyCodes to OF_KEY constants:
- macOS keyCode 126 (Up) → `OF_KEY_UP` (57357)
- macOS keyCode 125 (Down) → `OF_KEY_DOWN` (57359)
- macOS keyCode 123 (Left) → `OF_KEY_LEFT` (57419)
- macOS keyCode 124 (Right) → `OF_KEY_RIGHT` (57421)

Regular ASCII letters are mapped to lowercase (keyCode 37 → 108 = 'l').

## File Locations

- `src/render/metal/MetalRenderer.mm` - Metal rendering implementation
- `src/oflike/graphics/ofGraphics.cpp` - Drawing functions (ofDrawLine, ofDrawBox, etc.)
- `src/oflike/3d/ofMesh.cpp` - Mesh class, wireframe rendering, procedural mesh generation
- `src/platform/swiftui/MetalView.swift` - Keyboard event mapping
- `src/oflike/events/ofEvents.h` - Key constants and event types
