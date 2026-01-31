#include "OscReceiverApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <oflike/addons/ofxOsc/ofxOscMessage.h>
#include <iostream>
#include <sstream>

void OscReceiverApp::setup() {
    // Set up OSC receiver to listen on port 12345
    receiver.setup(12345);
    receiver.start(); // Start listener thread

    ofSetFrameRate(60);

    std::cout << "OSC Receiver Example" << std::endl;
    std::cout << "Listening on port: 12345" << std::endl;
    std::cout << "Run the osc_sender example (13) to send messages" << std::endl;
}

void OscReceiverApp::update() {
    // Check for waiting messages
    while (receiver.hasWaitingMessages()) {
        ofxOscMessage msg;
        receiver.getNextMessage(msg);

        messageCount++;

        // Handle different message types
        std::string address = msg.getAddress();

        if (address == "/mouse") {
            // Mouse position message
            if (msg.getNumArgs() >= 2) {
                mouseX = msg.getArgAsFloat(0);
                mouseY = msg.getArgAsFloat(1);
            }
            addMessage("Mouse: " + std::to_string(mouseX) + ", " + std::to_string(mouseY));
        }
        else if (address == "/int32") {
            int value = msg.getArgAsInt32(0);
            addMessage("Int32: " + std::to_string(value));
        }
        else if (address == "/float") {
            float value = msg.getArgAsFloat(0);
            addMessage("Float: " + std::to_string(value));
        }
        else if (address == "/string") {
            std::string value = msg.getArgAsString(0);
            addMessage("String: " + value);
        }
        else if (address == "/multi") {
            std::stringstream ss;
            ss << "Multi: ";
            ss << msg.getArgAsInt32(0) << ", ";
            ss << msg.getArgAsFloat(1) << ", ";
            ss << msg.getArgAsString(2) << ", ";
            ss << (msg.getArgAsBool(3) ? "true" : "false");
            addMessage(ss.str());
        }
        else if (address.find("/bundle/") == 0) {
            // Bundle message
            std::stringstream ss;
            ss << "Bundle: " << address << " (";
            for (size_t i = 0; i < msg.getNumArgs(); i++) {
                auto argType = msg.getArgType(i);
                if (argType == ofxOscArgType::OFXOSC_TYPE_INT32) {
                    ss << msg.getArgAsInt32(i);
                } else if (argType == ofxOscArgType::OFXOSC_TYPE_FLOAT) {
                    ss << msg.getArgAsFloat(i);
                } else if (argType == ofxOscArgType::OFXOSC_TYPE_STRING) {
                    ss << "\"" << msg.getArgAsString(i) << "\"";
                }
                if (i < msg.getNumArgs() - 1) ss << ", ";
            }
            ss << ")";
            addMessage(ss.str());
        }
        else {
            // Unknown message type
            addMessage("Unknown: " + address);
        }
    }
}

void OscReceiverApp::draw() {
    ofBackground(40);

    // Draw crosshair at received mouse position
    float screenX = mouseX * ofGetWidth();
    float screenY = mouseY * ofGetHeight();

    ofSetColor(0, 255, 255);
    ofDrawLine(screenX - 10, screenY, screenX + 10, screenY);
    ofDrawLine(screenX, screenY - 10, screenX, screenY + 10);
    ofDrawCircle(screenX, screenY, 20);

    // Draw info
    ofSetColor(255);
    // Note: Text rendering requires ofCoreText font
}

void OscReceiverApp::addMessage(const std::string& msg) {
    recentMessages.insert(recentMessages.begin(), msg);
    if (recentMessages.size() > maxMessages) {
        recentMessages.pop_back();
    }
    std::cout << msg << std::endl;
}

void OscReceiverApp::exit() {
    // Clean shutdown
    receiver.stop();
    receiver.shutdown();
}

void OscReceiverApp::keyPressed(int key) {
    (void)key;
}

void OscReceiverApp::keyReleased(int key) {
    (void)key;
}

void OscReceiverApp::mouseMoved(int x, int y) {
    (void)x; (void)y;
}

void OscReceiverApp::mouseDragged(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscReceiverApp::mousePressed(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscReceiverApp::mouseReleased(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void OscReceiverApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    (void)x; (void)y; (void)scrollX; (void)scrollY;
}

void OscReceiverApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

extern "C" ofBaseApp* ofCreateApp() {
    return new OscReceiverApp();
}
