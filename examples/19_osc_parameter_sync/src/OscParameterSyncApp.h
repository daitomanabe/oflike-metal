#pragma once

// Example 19: OSC Parameter Sync
// Demonstrates bidirectional parameter synchronization via OSC

#include <oflike/ofApp.h>
#include <oflike/addons/ofxOsc/ofxOscParameterSync.h>
#include <oflike/types/ofParameter.h>

class OscParameterSyncApp : public ofBaseApp {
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
    ofxOscParameterSync oscSync;

    // Parameters
    ofParameter<float> volume;
    ofParameter<int> frequency;
    ofParameter<bool> enabled;

    ofParameterGroup audioParams;
};
