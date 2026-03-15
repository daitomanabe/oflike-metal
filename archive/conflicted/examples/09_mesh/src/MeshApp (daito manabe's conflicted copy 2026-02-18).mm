#include "MeshApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <oflike/utils/ofLog.h>
#include <oflike/events/ofEvents.h>
#include <cmath>

using namespace oflike;

void MeshApp::setup() {
    ofSetFrameRate(60);
    ofBackground(30, 30, 35);
    ofEnableDepthTest();

    // Setup camera
    camera.setPosition(0, 4, 10);
    camera.lookAt(ofVec3f(0, 0, 0));
    camera.setNearClip(0.1f);
    camera.setFarClip(100.0f);

    // Setup lighting - brighter for better visibility
    light.setPointLight();
    light.setPosition(5, 5, 5);
    light.setDiffuseColor(ofColor(255, 255, 255));
    light.setSpecularColor(ofColor(255, 255, 255));
    light.setAmbientColor(ofColor(80, 80, 80));  // Brighter ambient
    light.setAttenuation(1.0f, 0.0f, 0.0f);  // No distance attenuation for testing

    // Setup materials - use WHITE for meshes with per-vertex colors
    // The vertex color will provide the actual color, material just controls lighting response
    material.setDiffuseColor(ofColor(255, 255, 255));
    material.setSpecularColor(ofColor(255, 255, 255));
    material.setAmbientColor(ofColor(100, 100, 100));  // Brighter ambient for visibility
    material.setShininess(64);

    // State
    currentMeshMode = 0;
    animationTime = 0.0f;
    animationEnabled = true;
    wireframeMode = false;
    showNormals = false;
    showVertexDebug = false;
    showBoundingBox = false;
    lightingEnabled = true;
    meshResolution = 20;

    // Build all meshes
    buildMeshes();

    // Console info
    ofLogNotice("09_mesh") << "Mesh demonstration started";
    ofLogNotice("Controls") << "1-7: Switch mesh modes, SPACE: Toggle animation";
    ofLogNotice("Controls") << "W: Wireframe, N: Show normals, L: Lighting, UP/DOWN: Resolution";
    printCurrentMode();
}

void MeshApp::update() {
    if (animationEnabled) {
        animationTime += ofGetLastFrameTime();
    }

    // Update camera rotation for automatic rotation
    float orbitAngle = animationTime * 0.3f;
    camera.setPosition(
        10.0f * std::cos(orbitAngle),
        4.0f + 2.0f * std::sin(animationTime * 0.5f),
        10.0f * std::sin(orbitAngle)
    );
    camera.lookAt(ofVec3f(0, 0, 0));

    // Update light position
    float lightAngle = animationTime * 0.8f;
    light.setPosition(
        8.0f * std::cos(lightAngle),
        6.0f,
        8.0f * std::sin(lightAngle)
    );
}

void MeshApp::draw() {
    // Enable lighting if requested
    if (lightingEnabled) {
        ofEnableLighting();
        light.enable();
        // IMPORTANT: Reset color to white before using materials
        // Vertex color multiplies with material, so must be white for proper lighting
        ofSetColor(255, 255, 255);
        material.begin();
    }

    // Draw current mesh
    camera.begin();

    drawCurrentMesh();

    camera.end();

    if (lightingEnabled) {
        material.end();
        light.disable();
        ofDisableLighting();
    }

    // Draw UI overlay
    drawUI();
}

void MeshApp::buildMeshes() {
    // Mode 0: Custom triangle mesh with per-vertex colors
    buildCustomTriangleMesh();

    // Mode 1: Procedural sphere (UV sphere)
    meshes[1] = ofMesh::sphere(2.0f, meshResolution);

    // Mode 2: Procedural box
    meshes[2] = ofMesh::box(3.0f, 3.0f, 3.0f);

    // Mode 3: Procedural plane with subdivisions
    meshes[3] = ofMesh::plane(4.0f, 4.0f, meshResolution / 4, meshResolution / 4);

    // Mode 4: Mesh with different primitive modes (line strip)
    buildLineStripMesh();

    // Mode 5: Mesh with points primitive mode
    buildPointsMesh();

    // Mode 6: Procedural icosphere (geodesic sphere)
    meshes[6] = ofMesh::icosphere(2.0f, 2);

    ofLogNotice("buildMeshes") << "Built 7 mesh modes";
}

void MeshApp::buildCustomTriangleMesh() {
    meshes[0].clear();
    meshes[0].setMode(OF_PRIMITIVE_TRIANGLES);

    // Create a pyramid with proper FACE NORMALS (non-indexed for hard edges)
    // Each triangle has its own vertices with the correct face normal

    // Define base positions
    ofVec3f apex(0, 2, 0);
    ofVec3f base0(-1.5f, -1, -1.5f);  // Front-left
    ofVec3f base1(1.5f, -1, -1.5f);   // Front-right
    ofVec3f base2(1.5f, -1, 1.5f);    // Back-right
    ofVec3f base3(-1.5f, -1, 1.5f);   // Back-left

    // Define colors for each base vertex
    ofColor colApex(255, 0, 0);       // Red
    ofColor col0(0, 255, 0);          // Green
    ofColor col1(0, 0, 255);          // Blue
    ofColor col2(255, 255, 0);        // Yellow
    ofColor col3(255, 0, 255);        // Magenta

    // Helper lambda to calculate face normal
    auto calcNormal = [](const ofVec3f& v0, const ofVec3f& v1, const ofVec3f& v2) -> ofVec3f {
        ofVec3f edge1 = v1 - v0;
        ofVec3f edge2 = v2 - v0;
        ofVec3f normal = edge1.getCrossed(edge2);
        normal.normalize();
        return normal;
    };

    // Front face (apex, base0, base1)
    ofVec3f normalFront = calcNormal(apex, base0, base1);
    meshes[0].addVertex(apex);   meshes[0].addColor(colApex); meshes[0].addNormal(normalFront);
    meshes[0].addVertex(base0);  meshes[0].addColor(col0);    meshes[0].addNormal(normalFront);
    meshes[0].addVertex(base1);  meshes[0].addColor(col1);    meshes[0].addNormal(normalFront);

    // Right face (apex, base1, base2)
    ofVec3f normalRight = calcNormal(apex, base1, base2);
    meshes[0].addVertex(apex);   meshes[0].addColor(colApex); meshes[0].addNormal(normalRight);
    meshes[0].addVertex(base1);  meshes[0].addColor(col1);    meshes[0].addNormal(normalRight);
    meshes[0].addVertex(base2);  meshes[0].addColor(col2);    meshes[0].addNormal(normalRight);

    // Back face (apex, base2, base3)
    ofVec3f normalBack = calcNormal(apex, base2, base3);
    meshes[0].addVertex(apex);   meshes[0].addColor(colApex); meshes[0].addNormal(normalBack);
    meshes[0].addVertex(base2);  meshes[0].addColor(col2);    meshes[0].addNormal(normalBack);
    meshes[0].addVertex(base3);  meshes[0].addColor(col3);    meshes[0].addNormal(normalBack);

    // Left face (apex, base3, base0)
    ofVec3f normalLeft = calcNormal(apex, base3, base0);
    meshes[0].addVertex(apex);   meshes[0].addColor(colApex); meshes[0].addNormal(normalLeft);
    meshes[0].addVertex(base3);  meshes[0].addColor(col3);    meshes[0].addNormal(normalLeft);
    meshes[0].addVertex(base0);  meshes[0].addColor(col0);    meshes[0].addNormal(normalLeft);

    // Bottom face (two triangles, normal pointing down)
    ofVec3f normalBottom(0, -1, 0);
    // Triangle 1: base0, base2, base1
    meshes[0].addVertex(base0);  meshes[0].addColor(col0);    meshes[0].addNormal(normalBottom);
    meshes[0].addVertex(base2);  meshes[0].addColor(col2);    meshes[0].addNormal(normalBottom);
    meshes[0].addVertex(base1);  meshes[0].addColor(col1);    meshes[0].addNormal(normalBottom);
    // Triangle 2: base0, base3, base2
    meshes[0].addVertex(base0);  meshes[0].addColor(col0);    meshes[0].addNormal(normalBottom);
    meshes[0].addVertex(base3);  meshes[0].addColor(col3);    meshes[0].addNormal(normalBottom);
    meshes[0].addVertex(base2);  meshes[0].addColor(col2);    meshes[0].addNormal(normalBottom);

    ofLogNotice("buildCustomTriangleMesh") << "Pyramid (face normals): " << meshes[0].getNumVertices()
                                            << " vertices, " << meshes[0].getNumIndices()
                                            << " indices (non-indexed)";
}

void MeshApp::buildLineStripMesh() {
    meshes[4].clear();
    meshes[4].setMode(OF_PRIMITIVE_LINE_STRIP);

    // Create a spiral line strip
    int segments = 100;
    float radius = 2.0f;
    float height = 4.0f;

    for (int i = 0; i < segments; i++) {
        float t = (float)i / (float)(segments - 1);
        float angle = t * 6.28318f * 4.0f;  // 4 revolutions
        float x = radius * std::cos(angle) * (1.0f - t * 0.5f);
        float y = -height * 0.5f + height * t;
        float z = radius * std::sin(angle) * (1.0f - t * 0.5f);

        meshes[4].addVertex(ofVec3f(x, y, z));

        // Color gradient from cyan to magenta
        ofColor color = ofColor::fromHsb((int)(t * 180.0f + 120.0f) % 256, 255, 255);
        meshes[4].addColor(color);
    }

    ofLogNotice("buildLineStripMesh") << "Spiral: " << meshes[4].getNumVertices() << " vertices";
}

void MeshApp::buildPointsMesh() {
    meshes[5].clear();
    meshes[5].setMode(OF_PRIMITIVE_POINTS);

    // Create a point cloud in a sphere distribution
    int numPoints = 1000;
    for (int i = 0; i < numPoints; i++) {
        // Random spherical coordinates
        float theta = ((float)rand() / RAND_MAX) * 6.28318f;
        float phi = ((float)rand() / RAND_MAX) * 3.14159f;
        float r = 2.0f * std::pow((float)rand() / RAND_MAX, 0.33f);  // Cubic distribution

        float x = r * std::sin(phi) * std::cos(theta);
        float y = r * std::sin(phi) * std::sin(theta);
        float z = r * std::cos(phi);

        meshes[5].addVertex(ofVec3f(x, y, z));

        // Color based on position
        ofColor color = ofColor::fromHsb(
            (int)((phi / 3.14159f) * 255.0f),
            255,
            (int)((r / 2.0f) * 255.0f)
        );
        meshes[5].addColor(color);
    }

    ofLogNotice("buildPointsMesh") << "Point cloud: " << meshes[5].getNumVertices() << " points";
}

void MeshApp::drawCurrentMesh() {
    if (currentMeshMode < 0 || currentMeshMode >= 7) return;

    ofPushMatrix();

    // Rotate mesh for better viewing
    ofRotateY(animationTime * 30.0f);
    ofRotateX(std::sin(animationTime * 0.5f) * 20.0f);

    // Draw mesh
    if (wireframeMode) {
        meshes[currentMeshMode].drawWireframe();
    } else {
        meshes[currentMeshMode].draw();
    }

    // Draw normals if requested
    if (showNormals) {
        drawMeshNormals(meshes[currentMeshMode]);
    }

    // Draw vertex debug points
    if (showVertexDebug) {
        drawVertexDebug(meshes[currentMeshMode]);
    }

    // Draw bounding box
    if (showBoundingBox) {
        drawBoundingBox(meshes[currentMeshMode]);
    }

    ofPopMatrix();
}

void MeshApp::drawMeshNormals(const ofMesh& mesh) {
    if (!mesh.hasNormals()) return;

    ofDisableLighting();
    ofSetLineWidth(2.0f);

    const auto& vertices = mesh.getVertices();
    const auto& normals = mesh.getNormals();
    ofPrimitiveMode mode = mesh.getMode();

    // For triangle meshes, draw normals at face centers
    if (mode == OF_PRIMITIVE_TRIANGLES && vertices.size() >= 3) {
        // Draw face normals at triangle centers
        for (size_t i = 0; i + 2 < vertices.size(); i += 3) {
            // Calculate face center
            ofVec3f center = (vertices[i] + vertices[i+1] + vertices[i+2]) / 3.0f;
            // Use the normal from first vertex of the triangle (all 3 should be same for face normals)
            ofVec3f normal = normals[i];

            ofVec3f end = center + normal * 0.5f;

            // Color code: green for outward-pointing, red for inward
            // (assuming positive Y is up, check if normal has positive component toward outside)
            ofSetColor(100, 255, 100);  // Green for face normals

            ofDrawLine(center.x, center.y, center.z, end.x, end.y, end.z);

            // Draw small sphere at normal tip
            ofDrawSphere(end.x, end.y, end.z, 0.03f);
        }
    } else {
        // For non-triangle meshes, draw at vertices
        ofSetColor(255, 255, 0);
        for (size_t i = 0; i < vertices.size() && i < normals.size(); i++) {
            ofVec3f start = vertices[i];
            ofVec3f end = start + normals[i] * 0.3f;
            ofDrawLine(start.x, start.y, start.z, end.x, end.y, end.z);
        }
    }

    if (lightingEnabled) {
        ofEnableLighting();
    }
}

void MeshApp::drawVertexDebug(const ofMesh& mesh) {
    ofDisableLighting();

    const auto& vertices = mesh.getVertices();
    const auto& colors = mesh.getColors();
    bool hasColors = mesh.hasColors();

    // Draw each vertex as a small sphere with index color
    for (size_t i = 0; i < vertices.size(); i++) {
        const ofVec3f& v = vertices[i];

        // Use vertex color if available, otherwise use rainbow based on index
        if (hasColors && i < colors.size()) {
            ofSetColor(colors[i]);
        } else {
            float hue = (float)i / (float)vertices.size() * 255.0f;
            ofColor c = ofColor::fromHsb((int)hue, 200, 255);
            ofSetColor(c);
        }

        ofDrawSphere(v.x, v.y, v.z, 0.05f);
    }

    // Draw vertex indices for first 20 vertices (to avoid clutter)
    ofSetColor(255, 255, 255);
    size_t maxLabels = std::min(vertices.size(), (size_t)20);
    for (size_t i = 0; i < maxLabels; i++) {
        const ofVec3f& v = vertices[i];
        // Note: ofDrawBitmapString in 3D requires screen projection
        // For now, just log to console
    }

    if (lightingEnabled) {
        ofEnableLighting();
    }
}

void MeshApp::drawBoundingBox(const ofMesh& mesh) {
    ofDisableLighting();

    const auto& vertices = mesh.getVertices();
    if (vertices.empty()) return;

    // Calculate bounding box
    ofVec3f minV = vertices[0];
    ofVec3f maxV = vertices[0];

    for (const auto& v : vertices) {
        minV.x = std::min(minV.x, v.x);
        minV.y = std::min(minV.y, v.y);
        minV.z = std::min(minV.z, v.z);
        maxV.x = std::max(maxV.x, v.x);
        maxV.y = std::max(maxV.y, v.y);
        maxV.z = std::max(maxV.z, v.z);
    }

    ofVec3f center = (minV + maxV) * 0.5f;
    ofVec3f size = maxV - minV;

    // Draw wireframe box
    ofSetColor(255, 200, 0);
    ofSetLineWidth(2.0f);
    ofNoFill();

    ofPushMatrix();
    ofTranslate(center.x, center.y, center.z);
    ofDrawBox(0, 0, 0, size.x, size.y, size.z);
    ofPopMatrix();

    ofFill();

    if (lightingEnabled) {
        ofEnableLighting();
    }
}

void MeshApp::drawUI() {
    ofDisableLighting();
    ofSetColor(255, 255, 255);

    int y = 30;
    ofDrawBitmapString("09_mesh - ofMesh API Demonstration", 20, y);
    y += 25;

    ofDrawBitmapString("Mode " + ofToString(currentMeshMode + 1) + ": " + getModeDescription(), 20, y);
    y += 25;

    // Mesh debug info
    const ofMesh& mesh = meshes[currentMeshMode];
    ofSetColor(200, 200, 255);
    ofDrawBitmapString("=== Mesh Debug Info ===", 20, y);
    y += 18;
    ofSetColor(255, 255, 255);
    ofDrawBitmapString("Vertices: " + ofToString((int)mesh.getNumVertices()), 20, y);
    y += 18;
    ofDrawBitmapString("Indices: " + ofToString((int)mesh.getNumIndices()) +
                      (mesh.hasIndices() ? " (indexed)" : " (non-indexed)"), 20, y);
    y += 18;
    ofDrawBitmapString("Primitive: " + getPrimitiveModeString(mesh.getMode()), 20, y);
    y += 18;
    ofDrawBitmapString("Has Normals: " + std::string(mesh.hasNormals() ? "Yes" : "No") +
                      (mesh.hasNormals() ? " (" + ofToString((int)mesh.getNormals().size()) + ")" : ""), 20, y);
    y += 18;
    ofDrawBitmapString("Has Colors: " + std::string(mesh.hasColors() ? "Yes" : "No") +
                      (mesh.hasColors() ? " (" + ofToString((int)mesh.getColors().size()) + ")" : ""), 20, y);
    y += 18;
    ofDrawBitmapString("Has TexCoords: " + std::string(mesh.hasTexCoords() ? "Yes" : "No"), 20, y);
    y += 25;

    // State info
    ofSetColor(200, 255, 200);
    ofDrawBitmapString("=== State ===", 20, y);
    y += 18;
    ofSetColor(255, 255, 255);
    ofDrawBitmapString("Animation: " + std::string(animationEnabled ? "ON" : "OFF"), 20, y);
    y += 18;
    ofDrawBitmapString("Wireframe: " + std::string(wireframeMode ? "ON" : "OFF"), 20, y);
    y += 18;
    ofDrawBitmapString("Show Normals: " + std::string(showNormals ? "ON" : "OFF"), 20, y);
    y += 18;
    ofDrawBitmapString("Vertex Debug: " + std::string(showVertexDebug ? "ON" : "OFF"), 20, y);
    y += 18;
    ofDrawBitmapString("Bounding Box: " + std::string(showBoundingBox ? "ON" : "OFF"), 20, y);
    y += 18;
    ofDrawBitmapString("Lighting: " + std::string(lightingEnabled ? "ON" : "OFF"), 20, y);
    y += 18;
    ofDrawBitmapString("Resolution: " + ofToString(meshResolution), 20, y);
    y += 25;

    ofDrawBitmapString("FPS: " + ofToString((int)ofGetFrameRate()), 20, y);

    // Keyboard shortcuts at bottom
    drawKeyboardShortcuts();
}

void MeshApp::drawKeyboardShortcuts() {
    ofSetColor(255, 255, 200);
    int y = ofGetHeight() - 200;

    ofDrawBitmapString("=== Keyboard Shortcuts ===", 20, y);
    y += 18;
    ofSetColor(255, 255, 255);
    ofDrawBitmapString("1-7: Switch mesh mode", 20, y);
    y += 18;
    ofDrawBitmapString("SPACE: Toggle animation", 20, y);
    y += 18;
    ofDrawBitmapString("W: Toggle wireframe", 20, y);
    y += 18;
    ofDrawBitmapString("N: Show/hide normals (yellow lines)", 20, y);
    y += 18;
    ofDrawBitmapString("V: Vertex debug (show vertex positions)", 20, y);
    y += 18;
    ofDrawBitmapString("B: Bounding box (yellow wireframe)", 20, y);
    y += 18;
    ofDrawBitmapString("L: Toggle lighting", 20, y);
    y += 18;
    ofDrawBitmapString("R: Reset camera/animation", 20, y);
    y += 18;
    ofDrawBitmapString("UP/DOWN: Change resolution", 20, y);
}

std::string MeshApp::getModeDescription() const {
    switch (currentMeshMode) {
        case 0: return "Custom Triangle Mesh (Pyramid with per-vertex colors)";
        case 1: return "Procedural Sphere (UV Sphere)";
        case 2: return "Procedural Box";
        case 3: return "Procedural Plane (Subdivided)";
        case 4: return "Line Strip (Spiral)";
        case 5: return "Points (Point Cloud)";
        case 6: return "Procedural Icosphere (Geodesic)";
        default: return "Unknown";
    }
}

std::string MeshApp::getPrimitiveModeString(ofPrimitiveMode mode) const {
    switch (mode) {
        case OF_PRIMITIVE_TRIANGLES: return "TRIANGLES";
        case OF_PRIMITIVE_TRIANGLE_STRIP: return "TRIANGLE_STRIP";
        case OF_PRIMITIVE_TRIANGLE_FAN: return "TRIANGLE_FAN";
        case OF_PRIMITIVE_LINES: return "LINES";
        case OF_PRIMITIVE_LINE_STRIP: return "LINE_STRIP";
        case OF_PRIMITIVE_LINE_LOOP: return "LINE_LOOP";
        case OF_PRIMITIVE_POINTS: return "POINTS";
        default: return "UNKNOWN";
    }
}

void MeshApp::printCurrentMode() {
    ofLogNotice("Mode " + ofToString(currentMeshMode + 1)) << getModeDescription();
    ofLogNotice() << "Vertices: " << meshes[currentMeshMode].getNumVertices()
                  << ", Indices: " << meshes[currentMeshMode].getNumIndices()
                  << ", Primitive: " << getPrimitiveModeString(meshes[currentMeshMode].getMode());
}

void MeshApp::keyPressed(int key) {
    switch (key) {
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
            currentMeshMode = key - '1';
            printCurrentMode();
            break;

        case ' ':
            animationEnabled = !animationEnabled;
            ofLogNotice("keyPressed") << "Animation: " << (animationEnabled ? "ON" : "OFF");
            break;

        case 'w':
        case 'W':
            wireframeMode = !wireframeMode;
            ofLogNotice("keyPressed") << "Wireframe: " << (wireframeMode ? "ON" : "OFF");
            break;

        case 'n':
        case 'N':
            showNormals = !showNormals;
            ofLogNotice("keyPressed") << "Show Normals: " << (showNormals ? "ON" : "OFF");
            break;

        case 'l':
        case 'L':
            lightingEnabled = !lightingEnabled;
            ofLogNotice("keyPressed") << "Lighting: " << (lightingEnabled ? "ON" : "OFF");
            break;

        case 'v':
        case 'V':
            showVertexDebug = !showVertexDebug;
            ofLogNotice("keyPressed") << "Vertex Debug: " << (showVertexDebug ? "ON" : "OFF");
            break;

        case 'b':
        case 'B':
            showBoundingBox = !showBoundingBox;
            ofLogNotice("keyPressed") << "Bounding Box: " << (showBoundingBox ? "ON" : "OFF");
            break;

        case 'r':
        case 'R':
            animationTime = 0.0f;
            camera.setPosition(0, 4, 10);
            camera.lookAt(ofVec3f(0, 0, 0));
            ofLogNotice("keyPressed") << "Reset camera and animation";
            break;
    }

    // Arrow keys for resolution - using OF_KEY constants
    if (key == OF_KEY_UP) {
        meshResolution += 4;
        if (meshResolution > 60) meshResolution = 60;
        buildMeshes();
        ofLogNotice("keyPressed") << "Resolution increased to " << meshResolution;
    }
    if (key == OF_KEY_DOWN) {
        meshResolution -= 4;
        if (meshResolution < 8) meshResolution = 8;
        buildMeshes();
        ofLogNotice("keyPressed") << "Resolution decreased to " << meshResolution;
    }
}

void MeshApp::windowResized(int w, int h) {
    camera.setAspectRatio((float)w / (float)h);
}

extern "C" ofBaseApp* ofCreateApp() {
    return new MeshApp();
}
