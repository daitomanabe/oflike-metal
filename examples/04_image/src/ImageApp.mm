#include "ImageApp.h"
#include <cmath>
#include <string>

void ImageApp::setup() {
    ofSetFrameRate(60);
    createTestImage();
    createTintedImage();
    createGrayscaleImage();
    createCroppedImage();
    createResizedImage();
}

void ImageApp::update() {
    time += 0.016f;
}

void ImageApp::draw() {
    ofBackground(40, 40, 45);

    float x = 50;
    float y = 100;

    switch (mode) {
        case 0:
            if (originalImage.isAllocated()) {
                ofSetColor(255);
                originalImage.draw(x, y);
            }
            break;

        case 1:
            if (tintedImage.isAllocated()) {
                ofSetColor(255);
                tintedImage.draw(x, y);
            }
            break;

        case 2:
            if (grayscaleImage.isAllocated()) {
                ofSetColor(255);
                grayscaleImage.draw(x, y);
            }
            break;

        case 3:
            if (croppedImage.isAllocated()) {
                ofSetColor(255);
                croppedImage.draw(x, y);
            }
            break;

        case 4:
            if (resizedImage.isAllocated()) {
                ofSetColor(255);
                resizedImage.draw(x, y);
            }
            break;

        case 5:
            drawImageWithEffects(x, y);
            break;
    }

    // Mode indicator
    ofSetColor(255);
    ofDrawBitmapString("Mode: " + std::to_string(mode) + " (Press SPACE to change)", 20, 30);
}

void ImageApp::keyPressed(int key) {
    if (key == ' ') {
        mode = (mode + 1) % 6;
    }
}

void ImageApp::windowResized(int w, int h) {
    (void)w; (void)h;
}

void ImageApp::createTestImage() {
    const int width = 512;
    const int height = 512;

    ofPixels pixels;
    pixels.allocate(width, height, OF_IMAGE_COLOR);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            float centerX = width / 2.0f;
            float centerY = height / 2.0f;
            float dist = std::sqrt((x - centerX) * (x - centerX) +
                                  (y - centerY) * (y - centerY));
            float maxDist = std::sqrt(centerX * centerX + centerY * centerY);

            unsigned char r = static_cast<unsigned char>(255 * (1.0f - dist / maxDist));
            unsigned char g = static_cast<unsigned char>(255 * (x / static_cast<float>(width)));
            unsigned char b = static_cast<unsigned char>(255 * (y / static_cast<float>(height)));

            pixels.setColor(x, y, ofColor(r, g, b));
        }
    }

    originalImage.setFromPixels(pixels);
}

void ImageApp::createTintedImage() {
    ofPixels pixels = originalImage.getPixels();

    for (size_t i = 0; i < pixels.size(); i += 3) {
        pixels[i + 0] = static_cast<unsigned char>(pixels[i + 0] * 1.2f);
        pixels[i + 1] = static_cast<unsigned char>(pixels[i + 1] * 0.7f);
        pixels[i + 2] = static_cast<unsigned char>(pixels[i + 2] * 1.1f);
    }

    tintedImage.setFromPixels(pixels);
}

void ImageApp::createGrayscaleImage() {
    ofPixels pixels = originalImage.getPixels();
    ofPixels grayPixels;
    grayPixels.allocate(pixels.getWidth(), pixels.getHeight(), OF_IMAGE_COLOR);

    for (int y = 0; y < pixels.getHeight(); y++) {
        for (int x = 0; x < pixels.getWidth(); x++) {
            ofColor color = pixels.getColor(x, y);
            unsigned char gray = static_cast<unsigned char>(
                0.299f * color.r + 0.587f * color.g + 0.114f * color.b
            );
            grayPixels.setColor(x, y, ofColor(gray, gray, gray));
        }
    }

    grayscaleImage.setFromPixels(grayPixels);
}

void ImageApp::createCroppedImage() {
    ofPixels pixels = originalImage.getPixels();
    int cropWidth = pixels.getWidth() / 2;
    int cropHeight = pixels.getHeight() / 2;
    int cropX = pixels.getWidth() / 4;
    int cropY = pixels.getHeight() / 4;

    ofPixels croppedPixels;
    croppedPixels.allocate(cropWidth, cropHeight, OF_IMAGE_COLOR);

    for (int y = 0; y < cropHeight; y++) {
        for (int x = 0; x < cropWidth; x++) {
            ofColor color = pixels.getColor(cropX + x, cropY + y);
            croppedPixels.setColor(x, y, color);
        }
    }

    croppedImage.setFromPixels(croppedPixels);
}

void ImageApp::createResizedImage() {
    ofPixels srcPixels = originalImage.getPixels();
    int srcW = srcPixels.getWidth();
    int srcH = srcPixels.getHeight();
    int dstW = 256;
    int dstH = 256;

    ofPixels dstPixels;
    dstPixels.allocate(dstW, dstH, OF_IMAGE_COLOR);

    for (int y = 0; y < dstH; y++) {
        for (int x = 0; x < dstW; x++) {
            int srcX = x * srcW / dstW;
            int srcY = y * srcH / dstH;
            ofColor color = srcPixels.getColor(srcX, srcY);
            dstPixels.setColor(x, y, color);
        }
    }

    resizedImage.setFromPixels(dstPixels);
}

void ImageApp::drawImageWithEffects(float x, float y) {
    if (!originalImage.isAllocated()) return;

    ofPushMatrix();
    ofTranslate(x + 256, y + 256);
    ofRotateZ(std::sin(time) * 15.0f);
    float scale = 1.0f + std::sin(time * 2.0f) * 0.2f;
    ofScale(scale, scale, 1.0f);
    ofSetColor(255, 200 + std::sin(time * 3.0f) * 55, 200);
    originalImage.draw(-256, -256);
    ofPopMatrix();
}

extern "C" ofBaseApp* ofCreateApp() {
    return new ImageApp();
}
