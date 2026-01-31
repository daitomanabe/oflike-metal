#include "TypographyApp.h"
#include <cmath>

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
    bodyFont.drawString("Basic text rendering with ofTrueTypeFont", x, y);

    // Section 2: Text Measurement
    y += 60;
    std::string measureText = "Measured Text";
    float textWidth = bodyFont.stringWidth(measureText);

    ofSetColor(100, 200, 255);
    bodyFont.drawString(measureText, x, y);

    ::ofRectangle bbox = bodyFont.getStringBoundingBox(measureText, x, y);
    ofNoFill();
    ofSetColor(255, 100, 100);
    ofSetLineWidth(1.0f);
    ofDrawRectangle(bbox.x, bbox.y, bbox.width, bbox.height);

    // Section 3: Letter Spacing
    y += 80;
    ofFill();
    ofSetColor(255, 200, 100);

    float originalSpacing = bodyFont.getLetterSpacing();

    bodyFont.setLetterSpacing(-2.0f);
    bodyFont.drawString("Tight spacing", x, y);

    y += 40;
    bodyFont.setLetterSpacing(0.0f);
    bodyFont.drawString("Normal spacing", x, y);

    y += 40;
    bodyFont.setLetterSpacing(8.0f);
    bodyFont.drawString("Wide spacing", x, y);

    bodyFont.setLetterSpacing(originalSpacing);

    // Section 4: Animated Wave Text
    y += 80;
    std::string waveText = "WAVE ANIMATION";
    float charX = x;

    for (size_t i = 0; i < waveText.length(); i++) {
        char c = waveText[i];
        if (c == ' ') {
            charX += bodyFont.stringWidth(" ");
            continue;
        }

        std::string charStr(1, c);
        float charWidth = bodyFont.stringWidth(charStr);
        float wave = std::sin(waveOffset + i * 0.3f) * 15.0f;
        float hue = fmod((i * 20.0f + time * 10.0f), 255.0f);
        ofColor color = ofColor::fromHsb(static_cast<unsigned char>(hue), 200, 255);
        ofSetColor(color.r, color.g, color.b);
        bodyFont.drawString(charStr, charX, y + wave);
        charX += charWidth + bodyFont.getLetterSpacing();
    }

    // Section 5: Multi-line Text
    y += 100;
    ofSetColor(150, 255, 150);

    std::vector<std::string> lines = {
        "Multi-line text rendering",
        "Line height control",
        "Paragraph formatting"
    };

    float lineSpacing = bodyFont.getLineHeight() * 1.5f;
    for (const auto& line : lines) {
        bodyFont.drawString(line, x, y);
        y += lineSpacing;
    }

    // Section 6: Japanese Text
    if (japaneseFont.isLoaded()) {
        y += 40;
        ofSetColor(255, 180, 200);
        japaneseFont.drawString("日本語テキスト表示", x, y);

        y += 35;
        ofSetColor(180, 180, 255);
        japaneseFont.drawString("こんにちは、世界！", x, y);
    }

    // Section 7: Code Example
    y += 60;
    ofSetColor(100, 255, 100);
    monoFont.drawString("// Code example with monospace font", x, y);
    y += 20;
    ofSetColor(150, 150, 150);
    monoFont.drawString("ofTrueTypeFont font;", x, y);
    y += 20;
    monoFont.drawString("font.load(\"Helvetica\", 24);", x, y);
    y += 20;
    monoFont.drawString("font.drawString(\"Hello\", 10, 10);", x, y);

    // Info Text
    float infoY = ofGetHeight() - 80;
    float infoX = ofGetWidth() - 300;

    ofSetColor(100, 100, 100);
    monoFont.drawString("FPS: " + ofToString(ofGetFrameRate(), 1), infoX, infoY);
    infoY += 20;
    monoFont.drawString("Fonts loaded: 4", infoX, infoY);
    infoY += 20;
    monoFont.drawString("Core Text Backend", infoX, infoY);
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
