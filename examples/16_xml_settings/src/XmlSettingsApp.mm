#include "XmlSettingsApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <cmath>
#include <algorithm>

void XmlSettingsApp::setup() {
    ofSetFrameRate(60);
    ofBackground(40);

    // Try to load existing settings
    if (xml.load("settings.xml")) {
        loadSettings();
        statusMessage = "Settings loaded from settings.xml";
        settingsLoaded = true;
    } else {
        // Create default settings
        createDefaultSettings();
        statusMessage = "Created default settings.xml";
    }
}

void XmlSettingsApp::loadSettings() {
    // Navigate into config tag
    if (xml.pushTag("config")) {

        // Window settings
        if (xml.pushTag("window")) {
            windowWidth = xml.getValue("width", 1920);
            windowHeight = xml.getValue("height", 1080);
            fullscreen = xml.getValue("fullscreen", false);
            xml.popTag(); // window
        }

        // Audio settings
        if (xml.pushTag("audio")) {
            volume = xml.getValue("volume", 0.75f);
            xml.popTag(); // audio
        }

        // User settings
        if (xml.pushTag("user")) {
            username = xml.getValue("name", std::string("user"));
            xml.popTag(); // user
        }

        xml.popTag(); // config
    }
}

void XmlSettingsApp::createDefaultSettings() {
    xml.clear();

    // Create config structure
    xml.addTag("config");
    xml.pushTag("config");

    // Window settings
    xml.addTag("window");
    xml.pushTag("window");
    xml.setValue("width", windowWidth);
    xml.setValue("height", windowHeight);
    xml.setValue("fullscreen", fullscreen);
    xml.popTag(); // window

    // Audio settings
    xml.addTag("audio");
    xml.pushTag("audio");
    xml.setValue("volume", volume);
    xml.popTag(); // audio

    // User settings
    xml.addTag("user");
    xml.pushTag("user");
    xml.setValue("name", username);
    xml.popTag(); // user

    xml.popTag(); // config

    // Save to file
    xml.save("settings.xml");
}

void XmlSettingsApp::saveSettings() {
    // Update values in XML
    xml.pushTag("config");

    xml.pushTag("window");
    xml.setValue("width", windowWidth);
    xml.setValue("height", windowHeight);
    xml.setValue("fullscreen", fullscreen);
    xml.popTag(); // window

    xml.pushTag("audio");
    xml.setValue("volume", volume);
    xml.popTag(); // audio

    xml.pushTag("user");
    xml.setValue("name", username);
    xml.popTag(); // user

    xml.popTag(); // config

    // Save to file
    if (xml.save("settings.xml")) {
        statusMessage = "Settings saved successfully";
    } else {
        statusMessage = "Failed to save settings";
    }
}

void XmlSettingsApp::update() {
    // Example: modify settings over time
    static float time = 0;
    time += ofGetLastFrameTime();

    // Oscillate volume
    volume = 0.5f + 0.5f * sin(time);
}

void XmlSettingsApp::draw() {
    ofBackground(40);

    // Draw info boxes
    float boxY = 50;
    float boxHeight = 150;

    // Title box
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 400, 40);
    ofSetColor(255, 200, 0);
    ofDrawRectangle(20, boxY, 400, 30);

    // Status box
    boxY += 60;
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 400, 30);

    // Settings box
    boxY += 50;
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 400, boxHeight);
    ofSetColor(0, 150, 255);
    ofDrawRectangle(20, boxY, 400, 25);

    // Volume bar visualization
    float volumeBarY = boxY + 80;
    ofSetColor(100);
    ofDrawRectangle(140, volumeBarY, 200, 20);
    ofSetColor(0, 255, 0);
    ofDrawRectangle(140, volumeBarY, volume * 200, 20);

    // Controls box
    boxY += boxHeight + 20;
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 400, 120);
    ofSetColor(150, 0, 255);
    ofDrawRectangle(20, boxY, 400, 25);

    // XML Structure visualization
    boxY += 140;
    ofSetColor(50);
    ofDrawRectangle(20, boxY, 400, 200);
    ofSetColor(100, 200, 100);
    ofDrawRectangle(20, boxY, 400, 25);

    // Draw XML structure visually as boxes
    float xmlX = 30;
    float xmlY = boxY + 40;
    float indent = 20;

    // Config tag
    ofSetColor(80, 80, 80);
    ofDrawRectangle(xmlX, xmlY, 380, 150);

    // Window tag
    ofSetColor(100, 80, 80);
    ofDrawRectangle(xmlX + indent, xmlY + 10, 170, 50);

    // Audio tag
    ofSetColor(80, 100, 80);
    ofDrawRectangle(xmlX + indent, xmlY + 70, 170, 30);

    // User tag
    ofSetColor(80, 80, 100);
    ofDrawRectangle(xmlX + indent + 180, xmlY + 10, 170, 50);
}

void XmlSettingsApp::keyPressed(int key) {
    // macOS key codes
    enum {
        kVK_ANSI_S = 1,
        kVK_ANSI_L = 37,
        kVK_ANSI_F = 3,
        kVK_UpArrow = 126,
        kVK_DownArrow = 125,
        kVK_LeftArrow = 123,
        kVK_RightArrow = 124
    };

    if (key == kVK_ANSI_S) {
        saveSettings();
    }
    else if (key == kVK_ANSI_L) {
        if (xml.load("settings.xml")) {
            loadSettings();
            statusMessage = "Settings reloaded from XML";
        } else {
            statusMessage = "Failed to load XML";
        }
    }
    else if (key == kVK_ANSI_F) {
        fullscreen = !fullscreen;
        statusMessage = "Fullscreen toggled (press 's' to save)";
    }
    else if (key == kVK_UpArrow) {
        windowHeight += 100;
        statusMessage = "Height increased (press 's' to save)";
    }
    else if (key == kVK_DownArrow) {
        windowHeight = std::max(480, windowHeight - 100);
        statusMessage = "Height decreased (press 's' to save)";
    }
    else if (key == kVK_RightArrow) {
        windowWidth += 100;
        statusMessage = "Width increased (press 's' to save)";
    }
    else if (key == kVK_LeftArrow) {
        windowWidth = std::max(640, windowWidth - 100);
        statusMessage = "Width decreased (press 's' to save)";
    }
}

void XmlSettingsApp::keyReleased(int key) {
    (void)key;
}

void XmlSettingsApp::mouseMoved(int x, int y) {
    (void)x; (void)y;
}

void XmlSettingsApp::mouseDragged(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void XmlSettingsApp::mousePressed(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void XmlSettingsApp::mouseReleased(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void XmlSettingsApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    (void)x; (void)y; (void)scrollX; (void)scrollY;
}

void XmlSettingsApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new XmlSettingsApp();
}
