#include "TcpClientApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/utils/ofUtils.h>
#include <oflike/utils/ofLog.h>
#include <cmath>

using namespace oflike;

void TcpClientApp::setup() {
    ofSetFrameRate(60);

    // Attempt to connect to server
    ofLog() << "Attempting to connect to " << serverHost << ":" << serverPort;
    connected = client.setup(serverHost, serverPort);

    if (connected) {
        ofLog() << "Connected to server!";
        ofLog() << "Remote IP: " << client.getRemoteIP();
        ofLog() << "Remote Port: " << client.getRemotePort();
    } else {
        ofLogError() << "Failed to connect: " << client.getError();
    }
}

void TcpClientApp::update() {
    // Check connection status
    connected = client.isConnected();

    if (connected) {
        // Send periodic messages
        float currentTime = ofGetElapsedTimef();
        if (currentTime - lastSendTime > sendInterval) {
            std::string message = messageToSend + " #" + std::to_string(messageCount++);
            int sent = client.sendMessage(message, "\n");
            if (sent > 0) {
                ofLog() << "Sent: " << message << " (" << sent << " bytes)";
            } else {
                ofLogError() << "Send failed: " << client.getError();
            }
            lastSendTime = currentTime;
        }

        // Check for received data
        std::string response = client.receiveMessage("\n");
        if (!response.empty()) {
            receivedData = response;
            ofLog() << "Received: " << receivedData;
        }
    }
}

void TcpClientApp::draw() {
    ofBackground(30);

    // Title
    ofSetColor(255);
    ofDrawRectangle(20, 20, 200, 30);

    // Connection status indicator
    float indicatorX = 250;
    float indicatorY = 35;
    float indicatorSize = 20;

    if (connected) {
        ofSetColor(0, 255, 0);  // Green = connected
    } else {
        ofSetColor(255, 0, 0);  // Red = disconnected
    }
    ofDrawCircle(indicatorX, indicatorY, indicatorSize / 2);

    // Info boxes
    float boxY = 80;
    float boxHeight = 60;
    float boxSpacing = 80;

    // Server info box
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 360, boxHeight);
    ofSetColor(255, 200, 0);
    ofDrawRectangle(20, boxY, 360, 25);

    // Connection details box
    boxY += boxSpacing;
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 360, boxHeight);
    ofSetColor(0, 150, 255);
    ofDrawRectangle(20, boxY, 360, 25);

    // Message counter box
    boxY += boxSpacing;
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 360, boxHeight);
    ofSetColor(150, 0, 255);
    ofDrawRectangle(20, boxY, 360, 25);

    // Received data box
    boxY += boxSpacing;
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 360, 80);
    ofSetColor(0, 255, 150);
    ofDrawRectangle(20, boxY, 360, 25);

    // Instructions box
    boxY += 100;
    ofSetColor(50);
    ofDrawRectangle(20, boxY, 360, 80);
    ofSetColor(200, 200, 200);
    ofDrawRectangle(20, boxY, 360, 25);

    // Visual representation: data flow
    if (connected && messageCount > 0) {
        // Animate data packets
        float time = ofGetElapsedTimef();
        float progress = fmod(time, sendInterval) / sendInterval;

        // Client -> Server (outgoing)
        ofSetColor(0, 150, 255, 200);
        float outX = 400 + progress * 200;
        ofDrawCircle(outX, 100, 10);
        ofSetColor(0, 150, 255, 100);
        ofDrawLine(400, 100, 600, 100);

        // Server -> Client (incoming)
        if (!receivedData.empty()) {
            float inProgress = fmod(time + sendInterval/2, sendInterval) / sendInterval;
            ofSetColor(0, 255, 150, 200);
            float inX = 600 - inProgress * 200;
            ofDrawCircle(inX, 150, 10);
            ofSetColor(0, 255, 150, 100);
            ofDrawLine(400, 150, 600, 150);
        }

        // Client box
        ofSetColor(100);
        ofDrawRectangle(370, 70, 60, 100);
        ofSetColor(255);
        ofDrawCircle(400, 120, 5);

        // Server box
        ofSetColor(80);
        ofDrawRectangle(570, 70, 60, 100);
        ofSetColor(255);
        ofDrawCircle(600, 120, 5);
    }

    // FPS indicator
    ofSetColor(255, 255, 255, 100);
    float fps = ofGetFrameRate();
    float barWidth = (fps / 60.0f) * 100.0f;
    ofDrawRectangle(ofGetWidth() - 110, 10, barWidth, 5);
}

void TcpClientApp::keyPressed(int key) {
    // macOS key codes
    enum {
        kVK_Space = 49,
        kVK_ANSI_R = 15,
        kVK_ANSI_D = 2
    };

    if (key == kVK_Space) {
        // Send message on spacebar
        if (connected) {
            std::string message = "Manual message #" + std::to_string(messageCount++);
            int sent = client.sendMessage(message, "\n");
            if (sent > 0) {
                ofLog() << "Manually sent: " << message;
            }
        }
    } else if (key == kVK_ANSI_R) {
        // Reconnect
        ofLog() << "Reconnecting...";
        client.close();
        connected = client.setup(serverHost, serverPort);
        messageCount = 0;
        receivedData.clear();
    } else if (key == kVK_ANSI_D) {
        // Disconnect
        ofLog() << "Disconnecting...";
        client.close();
        connected = false;
    }
}

void TcpClientApp::keyReleased(int key) {
    (void)key;
}

void TcpClientApp::mouseMoved(int x, int y) {
    (void)x; (void)y;
}

void TcpClientApp::mouseDragged(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void TcpClientApp::mousePressed(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void TcpClientApp::mouseReleased(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void TcpClientApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    (void)x; (void)y; (void)scrollX; (void)scrollY;
}

void TcpClientApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

void TcpClientApp::exit() {
    if (connected) {
        client.close();
        ofLog() << "Connection closed";
    }
}

extern "C" ofBaseApp* ofCreateApp() {
    return new TcpClientApp();
}
