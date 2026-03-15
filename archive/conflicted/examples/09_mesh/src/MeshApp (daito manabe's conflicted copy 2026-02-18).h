#pragma once

// 09_mesh - oflike-metal Example
//
// Demonstrates comprehensive mesh API:
// - ofMesh: vertices, normals, texcoords, colors, indices
// - Primitive modes: triangles, lines, points, triangle strip, triangle fan
// - Procedural mesh generation: sphere, box, plane, cone, cylinder, icosphere
// - Mesh manipulation: adding vertices, updating data, normals
// - Indexed vs non-indexed meshes
// - Lighting integration with materials
//
// Controls:
//   1-7:     Switch mesh modes (see console for mode names)
//   SPACE:   Toggle animation
//   W:       Toggle wireframe
//   N:       Toggle normals
//   L:       Toggle lighting
//   R:       Reset camera and animation
//   UP/DOWN: Adjust mesh resolution (where applicable)

#include <oflike/ofApp.h>
#include <oflike/3d/ofCamera.h>
#include <oflike/3d/ofMesh.h>
#include <oflike/lighting/ofLight.h>
#include <oflike/lighting/ofMaterial.h>
#include <oflike/types/ofColor.h>

class MeshApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void windowResized(int w, int h) override;

private:
    void buildMeshes();
    void buildCustomTriangleMesh();
    void buildLineStripMesh();
    void buildPointsMesh();
    void drawCurrentMesh();
    void drawMeshNormals(const oflike::ofMesh& mesh);
    void drawVertexDebug(const oflike::ofMesh& mesh);
    void drawBoundingBox(const oflike::ofMesh& mesh);
    void drawUI();
    void drawKeyboardShortcuts();
    std::string getModeDescription() const;
    std::string getPrimitiveModeString(oflike::ofPrimitiveMode mode) const;
    void printCurrentMode();

    // Camera and lighting
    oflike::ofCamera camera;
    oflike::ofLight light;
    oflike::ofMaterial material;

    // Meshes (7 different modes)
    oflike::ofMesh meshes[7];

    // State
    int currentMeshMode;
    float animationTime;
    bool animationEnabled;
    bool wireframeMode;
    bool showNormals;
    bool showVertexDebug;
    bool showBoundingBox;
    bool lightingEnabled;
    int meshResolution;
};
