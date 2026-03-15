#include "Primitives3DApp.h"
#include <cmath>

void Primitives3DApp::setup() {
    ofSetFrameRate(60);

    camera.setPosition(0, 0, cameraDistance);
    camera.lookAt(ofVec3f(0, 0, 0));
    camera.setNearClip(1.0f);
    camera.setFarClip(10000.0f);
    camera.setFov(60.0f);

    light.setPointLight();
    light.setPosition(200, 200, 200);
    light.setAmbientColor(ofColor(50, 50, 50));
    light.setDiffuseColor(ofColor(200, 200, 200));
    light.setSpecularColor(ofColor(255, 255, 255));

    redMaterial.setAmbientColor(ofColor(100, 20, 20));
    redMaterial.setDiffuseColor(ofColor(255, 50, 50));
    redMaterial.setSpecularColor(ofColor(255, 255, 255));
    redMaterial.setShininess(64.0f);

    greenMaterial.setAmbientColor(ofColor(20, 100, 20));
    greenMaterial.setDiffuseColor(ofColor(50, 255, 50));
    greenMaterial.setSpecularColor(ofColor(255, 255, 255));
    greenMaterial.setShininess(128.0f);

    blueMaterial.setAmbientColor(ofColor(20, 20, 100));
    blueMaterial.setDiffuseColor(ofColor(50, 50, 255));
    blueMaterial.setSpecularColor(ofColor(255, 255, 255));
    blueMaterial.setShininess(32.0f);

    yellowMaterial.setAmbientColor(ofColor(100, 100, 20));
    yellowMaterial.setDiffuseColor(ofColor(255, 255, 50));
    yellowMaterial.setSpecularColor(ofColor(255, 255, 255));
    yellowMaterial.setShininess(16.0f);

    cyanMaterial.setAmbientColor(ofColor(20, 100, 100));
    cyanMaterial.setDiffuseColor(ofColor(50, 255, 255));
    cyanMaterial.setSpecularColor(ofColor(255, 255, 255));
    cyanMaterial.setShininess(8.0f);

    magentaMaterial.setAmbientColor(ofColor(100, 20, 100));
    magentaMaterial.setDiffuseColor(ofColor(255, 50, 255));
    magentaMaterial.setSpecularColor(ofColor(255, 255, 255));
    magentaMaterial.setShininess(96.0f);
}

void Primitives3DApp::update() {
    if (rotating) {
        rotationAngle += 0.5f;
        if (rotationAngle >= 360.0f) {
            rotationAngle -= 360.0f;
        }
    }

    float radY = cameraRotationY * M_PI / 180.0f;
    float radX = cameraRotationX * M_PI / 180.0f;

    float x = cameraDistance * sin(radY) * cos(radX);
    float y = cameraDistance * sin(radX);
    float z = cameraDistance * cos(radY) * cos(radX);

    camera.setPosition(x, y, z);
    camera.lookAt(ofVec3f(0, 0, 0));
}

void Primitives3DApp::draw() {
    ofBackground(30);
    ofEnableDepthTest();

    if (lightingEnabled) {
        ofEnableLighting();
        light.enable();
    } else {
        ofDisableLighting();
    }

    camera.begin();
    drawAxes();

    // Reset color to white for lit primitives (vertex color multiplies lighting result)
    ofSetColor(255, 255, 255);

    // Row 1: Box, Sphere, Cylinder
    ofPushMatrix();
    ofTranslate(-150, -100, 0);
    ofRotateY(rotationAngle);
    ofRotateX(rotationAngle * 0.5f);
    if (lightingEnabled) redMaterial.begin();
    else ofSetColor(255, 50, 50);
    if (wireframeMode) ofNoFill();
    else ofFill();
    ofDrawBox(0, 0, 0, 80);
    if (lightingEnabled) redMaterial.end();
    ofPopMatrix();

    ofPushMatrix();
    ofTranslate(0, -100, 0);
    ofRotateY(rotationAngle * 1.5f);
    if (lightingEnabled) greenMaterial.begin();
    else ofSetColor(50, 255, 50);
    if (wireframeMode) ofNoFill();
    else ofFill();
    ofDrawSphere(0, 0, 0, 50);
    if (lightingEnabled) greenMaterial.end();
    ofPopMatrix();

    ofPushMatrix();
    ofTranslate(150, -100, 0);
    ofRotateY(rotationAngle);
    ofRotateX(90);
    if (lightingEnabled) blueMaterial.begin();
    else ofSetColor(50, 50, 255);
    if (wireframeMode) ofNoFill();
    else ofFill();
    ofDrawCylinder(0, 0, 0, 40, 100);
    if (lightingEnabled) blueMaterial.end();
    ofPopMatrix();

    // Row 2: Cone, Plane, IcoSphere
    ofPushMatrix();
    ofTranslate(-150, 100, 0);
    ofRotateY(rotationAngle * 2.0f);
    ofRotateX(180);
    if (lightingEnabled) yellowMaterial.begin();
    else ofSetColor(255, 255, 50);
    if (wireframeMode) ofNoFill();
    else ofFill();
    ofDrawCone(0, 0, 0, 50, 100);
    if (lightingEnabled) yellowMaterial.end();
    ofPopMatrix();

    ofPushMatrix();
    ofTranslate(0, 100, 0);
    ofRotateY(rotationAngle);
    ofRotateX(rotationAngle * 0.3f);
    if (lightingEnabled) cyanMaterial.begin();
    else ofSetColor(50, 255, 255);
    if (wireframeMode) ofNoFill();
    else ofFill();
    ofDrawPlane(0, 0, 0, 100, 100);
    if (lightingEnabled) cyanMaterial.end();
    ofPopMatrix();

    ofPushMatrix();
    ofTranslate(150, 100, 0);
    ofRotateY(rotationAngle * 0.7f);
    ofRotateX(rotationAngle * 0.4f);
    if (lightingEnabled) magentaMaterial.begin();
    else ofSetColor(255, 50, 255);
    if (wireframeMode) ofNoFill();
    else ofFill();
    ofDrawIcoSphere(0, 0, 0, 50);
    if (lightingEnabled) magentaMaterial.end();
    ofPopMatrix();

    camera.end();
    ofDisableDepthTest();
}

void Primitives3DApp::drawAxes() {
    float axisLength = 100.0f;
    ofSetLineWidth(3.0f);

    ofSetColor(255, 0, 0);
    ofDrawLine(0, 0, 0, axisLength, 0, 0);

    ofSetColor(0, 255, 0);
    ofDrawLine(0, 0, 0, 0, axisLength, 0);

    ofSetColor(0, 0, 255);
    ofDrawLine(0, 0, 0, 0, 0, axisLength);
}

void Primitives3DApp::keyPressed(int key) {
    if (key == ' ') {
        rotating = !rotating;
    } else if (key == 'l' || key == 'L') {
        lightingEnabled = !lightingEnabled;
    } else if (key == 'w' || key == 'W') {
        wireframeMode = !wireframeMode;
    }
}

void Primitives3DApp::mouseDragged(int x, int y, int button) {
    if (isDragging) {
        float deltaX = x - lastMouseX;
        float deltaY = y - lastMouseY;

        cameraRotationY += deltaX * 0.5f;
        cameraRotationX += deltaY * 0.5f;

        if (cameraRotationX > 89.0f) cameraRotationX = 89.0f;
        if (cameraRotationX < -89.0f) cameraRotationX = -89.0f;

        lastMouseX = x;
        lastMouseY = y;
    }
}

void Primitives3DApp::mousePressed(int x, int y, int button) {
    isDragging = true;
    lastMouseX = x;
    lastMouseY = y;
}

void Primitives3DApp::mouseReleased(int x, int y, int button) {
    isDragging = false;
}

void Primitives3DApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    cameraDistance -= scrollY * 10.0f;
    if (cameraDistance < 100.0f) cameraDistance = 100.0f;
    if (cameraDistance > 1000.0f) cameraDistance = 1000.0f;
}

void Primitives3DApp::windowResized(int w, int h) {
    camera.setAspectRatio(static_cast<float>(w) / static_cast<float>(h));
}

extern "C" ofBaseApp* ofCreateApp() {
    return new Primitives3DApp();
}
