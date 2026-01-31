#pragma once

// Example 16: XML Settings
// Demonstrates ofxXmlSettings for configuration persistence

#include <oflike/ofApp.h>
#include <oflike/addons/ofxXmlSettings/ofxXmlSettings.h>
#include <string>

class XmlSettingsApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;

    void keyPressed(int key) override;
    void keyReleased(int key) override;
    void mouseMoved(int x, int y) override;
    void mouseDragged(int x, int y, int button) override;
    void mousePressed(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void mouseScrolled(int x, int y, float scrollX, float scrollY) override;
    void windowResized(int w, int h) override;

private:
    void loadSettings();
    void createDefaultSettings();
    void saveSettings();

    ofxXmlSettings xml;

    // Settings values
    int windowWidth = 1920;
    int windowHeight = 1080;
    float volume = 0.75f;
    std::string username = "user";
    bool fullscreen = false;

    // Display state
    std::string statusMessage;
    bool settingsLoaded = false;
};
