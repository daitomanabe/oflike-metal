#include "TypographyApp.h"
#include <cmath>
#include <core/Context.h>
#include <render/DrawList.h>

void TypographyApp::setup() {
    ofSetFrameRate(60);

    titleFont.load("Helvetica-Bold", 48);
    bodyFont.load("Helvetica", 24);
    monoFont.load("Menlo", 16);
    japaneseFont.load("HiraginoSans-W3", 20);

    bodyFont.setLetterSpacing(2.0f);
}

void TypographyApp::update() {
    time += 0.016f;
    waveOffset += 0.05f;
}

void TypographyApp::draw() {
    ofBackground(30, 30, 35);

    float x = 50;
    float y = 80;

    // Section 1: Basic Text
    ofSetColor(255, 255, 255);
    titleFont.drawString("Typography", x, y);

    y += 80;
    ofSetColor(200, 200, 200);
    bodyFont.drawString("Text rendering demo", x, y);

    // Section 2: Japanese Text
    if (japaneseFont.isLoaded()) {
        y += 60;
        ofSetColor(255, 180, 200);
        japaneseFont.drawString("日本語", x, y);
    }

    // Section 3: Monospace
    y += 60;
    ofSetColor(100, 255, 100);
    monoFont.drawString("Monospace font", x, y);

    // Get vertex count before drawing debug info
    auto& drawList = Context::instance().getDrawList();
    size_t currentVertexCount = drawList.getVertex2DCount();
    size_t commandCount = drawList.getCommandCount();

    // Draw minimal debug info using bitmap string (low vertex cost)
    float debugX = ofGetWidth() - 280;
    float debugY = 20;

    ofSetColor(255, 255, 100);
    ofDrawBitmapString("=== Debug Info ===", debugX, debugY);
    debugY += 15;

    ofSetColor(200, 200, 200);
    ofDrawBitmapString("FPS: " + ofToString(ofGetFrameRate(), 1), debugX, debugY);
    debugY += 12;

    ofDrawBitmapString("2D Vertices: " + ofToString(currentVertexCount), debugX, debugY);
    debugY += 12;

    ofDrawBitmapString("Draw Commands: " + ofToString(commandCount), debugX, debugY);
    debugY += 12;

    float usage = (float)currentVertexCount / 262144.0f * 100.0f;
    ofDrawBitmapString("Buffer Usage: " + ofToString(usage, 1) + "%", debugX, debugY);
    debugY += 15;

    ofSetColor(150, 150, 150);
    ofDrawBitmapString("Vector font rendering", debugX, debugY);

    // Store for next frame comparison
    lastVertexCount = currentVertexCount;
    lastDrawCalls = commandCount;
}

void TypographyApp::keyPressed(int key) {
    if (key == ' ') {
        time = 0.0f;
        waveOffset = 0.0f;
    }
}

void TypographyApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new TypographyApp();
}
