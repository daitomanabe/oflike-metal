#include "ColorApp.h"
#include <cmath>

void ColorApp::setup() {
    ofSetFrameRate(60);
    color1 = ofColor::fromHex(0xFF6B35);
    color2 = ofColor::fromHex(0x004E89);
}

void ColorApp::update() {
    hue += 0.5f;
    if (hue >= 255.0f) hue = 0.0f;

    time += 0.01f;

    if (lerpDirection) {
        lerpAmount += 0.005f;
        if (lerpAmount >= 1.0f) {
            lerpAmount = 1.0f;
            lerpDirection = false;
        }
    } else {
        lerpAmount -= 0.005f;
        if (lerpAmount <= 0.0f) {
            lerpAmount = 0.0f;
            lerpDirection = true;
        }
    }

    lerpedColor = color1.lerp(color2, lerpAmount);
}

void ColorApp::draw() {
    ofBackground(20);

    float w = ofGetWidth();
    float h = ofGetHeight();
    float boxSize = 80.0f;
    float padding = 20.0f;
    float startY = 40.0f;

    // Row 1: Predefined Colors
    float row1Y = startY;
    drawColorBox(padding, row1Y, boxSize, ofColor::white, "white");
    drawColorBox(padding + (boxSize + padding) * 1, row1Y, boxSize, ofColor::gray, "gray");
    drawColorBox(padding + (boxSize + padding) * 2, row1Y, boxSize, ofColor::black, "black");
    drawColorBox(padding + (boxSize + padding) * 3, row1Y, boxSize, ofColor::red, "red");
    drawColorBox(padding + (boxSize + padding) * 4, row1Y, boxSize, ofColor::green, "green");
    drawColorBox(padding + (boxSize + padding) * 5, row1Y, boxSize, ofColor::blue, "blue");
    drawColorBox(padding + (boxSize + padding) * 6, row1Y, boxSize, ofColor::cyan, "cyan");
    drawColorBox(padding + (boxSize + padding) * 7, row1Y, boxSize, ofColor::magenta, "magenta");
    drawColorBox(padding + (boxSize + padding) * 8, row1Y, boxSize, ofColor::yellow, "yellow");

    // Row 2: HSB Color Cycling
    float row2Y = row1Y + boxSize + padding * 2;
    for (int i = 0; i < 9; i++) {
        float h = hue + i * 28.0f;
        if (h >= 255.0f) h -= 255.0f;
        ofColor hsbColor = ofColor::fromHsb(h, 255, 255);
        drawColorBox(padding + (boxSize + padding) * i, row2Y, boxSize, hsbColor, "HSB");
    }

    // Row 3: Saturation Variation
    float row3Y = row2Y + boxSize + padding * 2;
    for (int i = 0; i < 9; i++) {
        float saturation = i * 32.0f;
        ofColor satColor = ofColor::fromHsb(hue, saturation, 255);
        drawColorBox(padding + (boxSize + padding) * i, row3Y, boxSize, satColor, "Sat");
    }

    // Row 4: Brightness Variation
    float row4Y = row3Y + boxSize + padding * 2;
    for (int i = 0; i < 9; i++) {
        float brightness = 32.0f + i * 28.0f;
        ofColor brightColor = ofColor::fromHsb(hue, 255, brightness);
        drawColorBox(padding + (boxSize + padding) * i, row4Y, boxSize, brightColor, "Brt");
    }

    // Row 5: Hex Colors
    float row5Y = row4Y + boxSize + padding * 2;
    drawColorBox(padding + (boxSize + padding) * 0, row5Y, boxSize, ofColor::fromHex(0xFF6B35), "Hex1");
    drawColorBox(padding + (boxSize + padding) * 1, row5Y, boxSize, ofColor::fromHex(0xF7931E), "Hex2");
    drawColorBox(padding + (boxSize + padding) * 2, row5Y, boxSize, ofColor::fromHex(0xFDC830), "Hex3");
    drawColorBox(padding + (boxSize + padding) * 3, row5Y, boxSize, ofColor::fromHex(0xC5D86D), "Hex4");
    drawColorBox(padding + (boxSize + padding) * 4, row5Y, boxSize, ofColor::fromHex(0x83D475), "Hex5");
    drawColorBox(padding + (boxSize + padding) * 5, row5Y, boxSize, ofColor::fromHex(0x00B4D8), "Hex6");
    drawColorBox(padding + (boxSize + padding) * 6, row5Y, boxSize, ofColor::fromHex(0x0077B6), "Hex7");
    drawColorBox(padding + (boxSize + padding) * 7, row5Y, boxSize, ofColor::fromHex(0x004E89), "Hex8");
    drawColorBox(padding + (boxSize + padding) * 8, row5Y, boxSize, ofColor::fromHex(0x6A4C93), "Hex9");

    // Row 6: Color Lerp
    float row6Y = row5Y + boxSize + padding * 2;
    drawColorBox(padding, row6Y, boxSize, color1, "Src1");
    drawColorBox(padding + (boxSize + padding) * 1, row6Y, boxSize, color2, "Src2");
    drawColorBox(padding + (boxSize + padding) * 2, row6Y, boxSize, lerpedColor, "Lerp");

    for (int i = 0; i < 6; i++) {
        float t = i / 5.0f;
        ofColor gradColor = color1.lerp(color2, t);
        drawColorBox(padding + (boxSize + padding) * (3 + i), row6Y, boxSize, gradColor, "");
    }

    // Bottom: Animated Color Wave
    float waveY = row6Y + boxSize + padding * 2;
    int waveCount = static_cast<int>(w / 4);

    ofFill();
    for (int i = 0; i < waveCount; i++) {
        float x = i * 4.0f;
        float colorHue = fmod(hue + i * 2.0f + time * 50.0f, 255.0f);
        float brightness = 128.0f + 127.0f * sin(i * 0.1f + time * 2.0f);

        ofColor waveColor = ofColor::fromHsb(colorHue, 255, brightness);
        ofSetColor(waveColor.r, waveColor.g, waveColor.b);

        float barHeight = 40.0f + 30.0f * sin(i * 0.15f + time * 3.0f);
        ofDrawRectangle(x, waveY, 4, barHeight);
    }

    // FPS indicator
    ofSetColor(255);
    float fps = ofGetFrameRate();
    drawFPSIndicator(w - 80, h - 30, fps);
}

void ColorApp::keyPressed(int key) {
    if (key == ' ') {
        hue = 0.0f;
        time = 0.0f;
        lerpAmount = 0.0f;
        lerpDirection = true;
    }
}

void ColorApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

void ColorApp::drawColorBox(float x, float y, float size, const ofColor& color, const char* label) {
    ofFill();
    ofSetColor(color.r, color.g, color.b);
    ofDrawRectangle(x, y, size, size);

    ofNoFill();
    ofSetColor(255);
    ofSetLineWidth(1.0f);
    ofDrawRectangle(x, y, size, size);

    if (label && label[0] != '\0') {
        ofFill();
        ofSetColor(255);
        ofDrawCircle(x + 5, y + 5, 2);
    }
}

void ColorApp::drawFPSIndicator(float x, float y, float fps) {
    float barWidth = 60.0f;
    float barHeight = 10.0f;
    float fillAmount = (fps / 60.0f) * barWidth;

    ofNoFill();
    ofSetColor(100);
    ofSetLineWidth(1.0f);
    ofDrawRectangle(x, y, barWidth, barHeight);

    ofFill();
    if (fps >= 55.0f) {
        ofSetColor(0, 255, 0);
    } else if (fps >= 30.0f) {
        ofSetColor(255, 255, 0);
    } else {
        ofSetColor(255, 0, 0);
    }
    ofDrawRectangle(x, y, fillAmount, barHeight);
}

extern "C" ofBaseApp* ofCreateApp() {
    return new ColorApp();
}
