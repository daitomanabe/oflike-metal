#include "ImageApp.h"
#include <cmath>
#include <string>

void ImageApp::setup() {
    ofSetFrameRate(60);

    // Load debug font
    debugFont.load("Helvetica", 18);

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
    float y = 150;

    // Draw mode description at top
    std::string modeTitle;
    std::string modeDesc;
    std::string expectedBehavior;

    switch (mode) {
        case 0:
            modeTitle = "Mode 0: Original Image";
            modeDesc = "512x512 gradient pattern (center=bright, edges=dark)";
            expectedBehavior = "Shows: Colorful gradient circle pattern";
            if (originalImage.isAllocated()) {
                ofSetColor(255);
                originalImage.draw(x, y);
            }
            break;

        case 1:
            modeTitle = "Mode 1: Tinted Image";
            modeDesc = "Red/Purple tint applied (R*1.2, G*0.7, B*1.1)";
            expectedBehavior = "Shows: Same pattern with purple/magenta tint";
            if (tintedImage.isAllocated()) {
                ofSetColor(255);
                tintedImage.draw(x, y);
            }
            break;

        case 2:
            modeTitle = "Mode 2: Grayscale Image";
            modeDesc = "Converted to grayscale (luminance formula)";
            expectedBehavior = "Shows: Black and white version of gradient";
            if (grayscaleImage.isAllocated()) {
                ofSetColor(255);
                grayscaleImage.draw(x, y);
            }
            break;

        case 3:
            modeTitle = "Mode 3: Cropped Image";
            modeDesc = "Center 256x256 region extracted";
            expectedBehavior = "Shows: Smaller image (center portion only)";
            if (croppedImage.isAllocated()) {
                ofSetColor(255);
                croppedImage.draw(x, y);
            }
            break;

        case 4:
            modeTitle = "Mode 4: Resized Image";
            modeDesc = "Downscaled to 256x256";
            expectedBehavior = "Shows: Smaller version of full gradient";
            if (resizedImage.isAllocated()) {
                ofSetColor(255);
                resizedImage.draw(x, y);
            }
            break;

        case 5:
            modeTitle = "Mode 5: Animated Effects";
            modeDesc = "Rotation, scaling, color pulsing animation";
            expectedBehavior = "Shows: Image rotating and pulsing";
            drawImageWithEffects(x, y);
            break;
    }

    // Draw debug info panel at top
    ofSetColor(255, 255, 100);
    if (debugFont.isLoaded()) {
        debugFont.drawString(modeTitle, 20, 30);
        ofSetColor(200, 200, 200);
        debugFont.drawString(modeDesc, 20, 55);
        ofSetColor(100, 255, 100);
        debugFont.drawString(expectedBehavior, 20, 80);
        ofSetColor(180, 180, 180);
        debugFont.drawString("Press SPACE to change mode (0->1->2->3->4->5->0...)", 20, 110);
    } else {
        // Fallback to bitmap string
        ofDrawBitmapString(modeTitle, 20, 30);
        ofDrawBitmapString(modeDesc, 20, 50);
        ofDrawBitmapString(expectedBehavior, 20, 70);
        ofDrawBitmapString("Press SPACE to change mode", 20, 90);
    }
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

    // Use getColor/setColor for correct pixel access regardless of channel count
    for (int y = 0; y < pixels.getHeight(); y++) {
        for (int x = 0; x < pixels.getWidth(); x++) {
            ofColor color = pixels.getColor(x, y);
            // Apply tint: boost red, reduce green, slightly boost blue
            color.r = static_cast<unsigned char>(std::min(255.0f, color.r * 1.2f));
            color.g = static_cast<unsigned char>(color.g * 0.7f);
            color.b = static_cast<unsigned char>(std::min(255.0f, color.b * 1.1f));
            pixels.setColor(x, y, color);
        }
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
