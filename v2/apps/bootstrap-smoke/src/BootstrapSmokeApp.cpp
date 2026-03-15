#include "BootstrapSmokeApp.h"

void BootstrapSmokeApp::setup() {
ofSetBackgroundColor(16);
}

void BootstrapSmokeApp::update() {
}

void BootstrapSmokeApp::draw() {
ofSetColor(255);
ofDrawBitmapString("V2 bootstrap app", 32, 48);
}

extern "C" ofBaseApp* ofCreateApp() {
return new BootstrapSmokeApp();
}
