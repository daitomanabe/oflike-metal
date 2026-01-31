#include "OscSenderApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <oflike/addons/ofxOsc/ofxOscBundle.h>
#include <iostream>

void OscSenderApp::setup() {
    // Set up OSC sender to send to localhost:12345
    sender.setup("127.0.0.1", 12345);

    ofSetFrameRate(60);

    std::cout << "OSC Sender Example" << std::endl;
    std::cout << "Sending to: 127.0.0.1:12345" << std::endl;
    std::cout << "Press keys 1-5 to send different message types" << std::endl;
    std::cout << "Move mouse to send position updates" << std::endl;
}

void OscSenderApp::update() {
    // Send mouse position every frame
    ofxOscMessage msg;
    msg.setAddress("/mouse");
    msg.addFloatArg(mouseXNormalized);
    msg.addFloatArg(mouseYNormalized);
    sender.sendMessage(msg);

    messageCount++;
}

void OscSenderApp::draw() {
    ofBackground(40);

    // Draw crosshair at mouse position
    float mouseX = mouseXNormalized * ofGetWidth();
    float mouseY = mouseYNormalized * ofGetHeight();

    ofSetColor(0, 255, 255);
    ofDrawLine(mouseX - 10, mouseY, mouseX + 10, mouseY);
    ofDrawLine(mouseX, mouseY - 10, mouseX, mouseY + 10);
    ofDrawCircle(mouseX, mouseY, 20);

    // Draw info text
    ofSetColor(255);
    // Note: Text rendering requires ofCoreText font
}

void OscSenderApp::mouseMoved(int x, int y) {
    // Normalize mouse coordinates to 0-1 range
    mouseXNormalized = (float)x / ofGetWidth();
    mouseYNormalized = (float)y / ofGetHeight();
}

void OscSenderApp::keyPressed(int key) {
    // Use macOS key codes
    enum {
        kVK_ANSI_1 = 18,
        kVK_ANSI_2 = 19,
        kVK_ANSI_3 = 20,
        kVK_ANSI_4 = 21,
        kVK_ANSI_5 = 23
    };

    if (key == kVK_ANSI_1) {
        // Send int32 message
        ofxOscMessage msg;
        msg.setAddress("/int32");
        msg.addIntArg(42);
        sender.sendMessage(msg);
        std::cout << "Sent int32: 42" << std::endl;
    }
    else if (key == kVK_ANSI_2) {
        // Send float message
        ofxOscMessage msg;
        msg.setAddress("/float");
        msg.addFloatArg(3.14159f);
        sender.sendMessage(msg);
        std::cout << "Sent float: 3.14159" << std::endl;
    }
    else if (key == kVK_ANSI_3) {
        // Send string message
        ofxOscMessage msg;
        msg.setAddress("/string");
        msg.addStringArg("Hello OSC!");
        sender.sendMessage(msg);
        std::cout << "Sent string: Hello OSC!" << std::endl;
    }
    else if (key == kVK_ANSI_4) {
        // Send message with multiple arguments
        ofxOscMessage msg;
        msg.setAddress("/multi");
        msg.addIntArg(100);
        msg.addFloatArg(2.718f);
        msg.addStringArg("multi-arg");
        msg.addBoolArg(true);
        sender.sendMessage(msg);
        std::cout << "Sent multi-arg message" << std::endl;
    }
    else if (key == kVK_ANSI_5) {
        // Send OSC bundle (multiple messages)
        ofxOscBundle bundle;

        ofxOscMessage msg1;
        msg1.setAddress("/bundle/msg1");
        msg1.addStringArg("First message in bundle");
        bundle.addMessage(msg1);

        ofxOscMessage msg2;
        msg2.setAddress("/bundle/msg2");
        msg2.addIntArg(123);
        msg2.addFloatArg(4.56f);
        bundle.addMessage(msg2);

        ofxOscMessage msg3;
        msg3.setAddress("/bundle/msg3");
        msg3.addStringArg("Last message in bundle");
        bundle.addMessage(msg3);

        sender.sendBundle(bundle);
        std::cout << "Sent bundle with 3 messages" << std::endl;
    }
}

void OscSenderApp::keyReleased(int key) {
    (void)key;
}

void OscSenderApp::mouseDragged(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscSenderApp::mousePressed(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscSenderApp::mouseReleased(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscSenderApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    (void)x; (void)y; (void)scrollX; (void)scrollY;
}

void OscSenderApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new OscSenderApp();
}
