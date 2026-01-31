#include "UdpSenderApp.h"
#include <oflike/graphics/ofGraphics.h>
#include <oflike/math/ofMath.h>
#include <oflike/utils/ofUtils.h>
#include <oflike/utils/ofLog.h>
#include <cmath>
#include <algorithm>

using namespace oflike;

void UdpSenderApp::setup() {
    ofSetFrameRate(60);

    // Connect to remote host
    ofLog() << "Connecting to " << remoteHost << ":" << remotePort;
    connected = udp.connect(remoteHost, remotePort);

    if (connected) {
        ofLog() << "UDP sender ready";
        ofLog() << "Target: " << remoteHost << ":" << remotePort;
    } else {
        ofLogError() << "Failed to setup UDP: " << udp.getError();
    }
}

void UdpSenderApp::update() {
    if (!connected) {
        return;
    }

    // Send periodic messages
    float currentTime = ofGetElapsedTimef();
    if (currentTime - lastSendTime > sendInterval) {
        sendMessage();
        lastSendTime = currentTime;
    }
}

void UdpSenderApp::sendMessage() {
    // Create message with timestamp
    std::string message = "UDP Message #" + std::to_string(messageCount) +
                        " | Time: " + std::to_string(ofGetElapsedTimef());
    messageCount++;

    // Send message
    int sent = udp.send(message.c_str(), message.length());

    if (sent > 0) {
        totalBytesSent += sent;
        ofLog() << "Sent: " << message << " (" << sent << " bytes)";
    } else {
        ofLogError() << "Send failed: " << udp.getError();
    }
}

void UdpSenderApp::draw() {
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

    // Target info box
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 360, boxHeight);
    ofSetColor(255, 200, 0);
    ofDrawRectangle(20, boxY, 360, 25);

    // Statistics box
    boxY += boxSpacing;
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 360, boxHeight);
    ofSetColor(0, 150, 255);
    ofDrawRectangle(20, boxY, 360, 25);

    // Message info box
    boxY += boxSpacing;
    ofSetColor(60);
    ofDrawRectangle(20, boxY, 360, boxHeight);
    ofSetColor(150, 0, 255);
    ofDrawRectangle(20, boxY, 360, 25);

    // Visual representation: UDP sender
    if (connected && messageCount > 0) {
        // Animate UDP packets
        float time = ofGetElapsedTimef();
        float progress = fmod(time, sendInterval) / sendInterval;

        // Sender box (left)
        float senderX = 450;
        float senderY = 150;
        ofSetColor(100);
        ofDrawRectangle(senderX - 30, senderY - 40, 60, 80);
        ofSetColor(0, 255, 0);
        ofDrawCircle(senderX, senderY, 10);

        // Receiver box (right)
        float receiverX = 600;
        float receiverY = 150;
        ofSetColor(80);
        ofDrawRectangle(receiverX - 30, receiverY - 40, 60, 80);
        ofSetColor(0, 150, 255);
        ofDrawCircle(receiverX, receiverY, 10);

        // Connection line (dashed for UDP)
        ofSetColor(100, 100, 100, 100);
        int numDashes = 10;
        for (int i = 0; i < numDashes; i++) {
            if (i % 2 == 0) {
                float x1 = senderX + (receiverX - senderX) * (i / (float)numDashes);
                float x2 = senderX + (receiverX - senderX) * ((i + 1) / (float)numDashes);
                ofDrawLine(x1, senderY, x2, receiverY);
            }
        }

        // Animated packets
        ofSetColor(0, 255, 150, 200);
        float packetX = senderX + (receiverX - senderX) * progress;
        float packetY = senderY + (receiverY - senderY) * progress;
        ofDrawCircle(packetX, packetY, 8);

        // Multiple packets at different positions
        for (int i = 1; i <= 3; i++) {
            float offset = i * 0.2f;
            float multiProgress = fmod(progress - offset, 1.0f);
            if (multiProgress > 0) {
                float alpha = 200 * (1.0f - multiProgress);
                ofSetColor(0, 255, 150, alpha);
                float mpX = senderX + (receiverX - senderX) * multiProgress;
                float mpY = senderY + (receiverY - senderY) * multiProgress;
                ofDrawCircle(mpX, mpY, 6);
            }
        }

        // UDP label
        ofSetColor(200, 200, 200);
        ofDrawRectangle(senderX + 50, senderY - 30, 50, 20);
    }

    // Instructions box
    boxY += boxSpacing;
    ofSetColor(50);
    ofDrawRectangle(20, boxY, 360, 100);
    ofSetColor(200, 200, 200);
    ofDrawRectangle(20, boxY, 360, 25);

    // Rate visualization
    float rateY = boxY + 120;
    ofSetColor(100);
    ofDrawRectangle(20, rateY, 360, 40);

    // Rate bar
    float rateProgress = fmod(ofGetElapsedTimef() - lastSendTime, sendInterval) / sendInterval;
    ofSetColor(0, 255, 150);
    ofDrawRectangle(25, rateY + 5, 350 * rateProgress, 30);

    // FPS indicator
    ofSetColor(255, 255, 255, 100);
    float fps = ofGetFrameRate();
    float barWidth = (fps / 60.0f) * 100.0f;
    ofDrawRectangle(ofGetWidth() - 110, 10, barWidth, 5);
}

void UdpSenderApp::keyPressed(int key) {
    // macOS key codes
    enum {
        kVK_Space = 49,
        kVK_ANSI_Equal = 24,
        kVK_ANSI_Minus = 27,
        kVK_ANSI_R = 15,
        kVK_ANSI_B = 11
    };

    if (key == kVK_Space) {
        // Send manual message on spacebar
        if (connected) {
            sendMessage();
        }
    } else if (key == kVK_ANSI_Equal) {
        // Increase send rate
        sendInterval = std::max(0.1f, sendInterval - 0.5f);
        ofLog() << "Send interval: " << sendInterval << "s";
    } else if (key == kVK_ANSI_Minus) {
        // Decrease send rate
        sendInterval = std::min(10.0f, sendInterval + 0.5f);
        ofLog() << "Send interval: " << sendInterval << "s";
    } else if (key == kVK_ANSI_R) {
        // Reset statistics
        messageCount = 0;
        totalBytesSent = 0;
        ofLog() << "Statistics reset";
    } else if (key == kVK_ANSI_B) {
        // Send burst of messages
        if (connected) {
            for (int i = 0; i < 10; i++) {
                sendMessage();
            }
            ofLog() << "Sent burst of 10 messages";
        }
    }
}

void UdpSenderApp::keyReleased(int key) {
    (void)key;
}

void UdpSenderApp::mouseMoved(int x, int y) {
    (void)x; (void)y;
}

void UdpSenderApp::mouseDragged(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void UdpSenderApp::mousePressed(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void UdpSenderApp::mouseReleased(int x, int y, int button) {
    (void)x; (void)y; (void)button;
}

void UdpSenderApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    (void)x; (void)y; (void)scrollX; (void)scrollY;
}

void UdpSenderApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

void UdpSenderApp::exit() {
    if (connected) {
        udp.close();
        ofLog() << "UDP sender closed";
    }
}

extern "C" ofBaseApp* ofCreateApp() {
    return new UdpSenderApp();
}
