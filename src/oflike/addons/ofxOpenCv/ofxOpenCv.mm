#include "ofxOpenCv.h"
#import <Vision/Vision.h>
#import <CoreImage/CoreImage.h>
#import <Foundation/Foundation.h>

namespace oflike {
namespace ofxCv {

class VisionDetector::Impl {
public:
    // Nothing needed for now - Vision requests are stateless
};

VisionDetector::VisionDetector() : impl_(new Impl()) {
}

VisionDetector::~VisionDetector() {
    delete impl_;
}

void VisionDetector::setMinimumConfidence(float confidence) {
    minConfidence_ = confidence;
}

bool VisionDetector::detectFaces(const ofPixels& pixels, std::vector<FaceDetection>& faces) {
    faces.clear();
    lastError_.clear();

    if (!pixels.isAllocated()) {
        lastError_ = "Pixels not allocated";
        return false;
    }

    int width = pixels.getWidth();
    int height = pixels.getHeight();
    int channels = pixels.getNumChannels();

    if (width <= 0 || height <= 0) {
        lastError_ = "Invalid image dimensions";
        return false;
    }

    @autoreleasepool {
        // Create CGImage from pixel data
        CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
        if (!colorSpace) {
            lastError_ = "Failed to create color space";
            return false;
        }

        CGBitmapInfo bitmapInfo;
        int bytesPerPixel;

        if (channels == 4) {
            bitmapInfo = kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big;
            bytesPerPixel = 4;
        } else if (channels == 3) {
            bitmapInfo = kCGImageAlphaNone | kCGBitmapByteOrder32Big;
            bytesPerPixel = 3;
        } else {
            CGColorSpaceRelease(colorSpace);
            lastError_ = "Unsupported pixel format (need RGB or RGBA)";
            return false;
        }

        size_t bytesPerRow = width * bytesPerPixel;
        size_t dataSize = bytesPerRow * height;

        CGContextRef context = CGBitmapContextCreate(
            (void*)pixels.getData(),
            width,
            height,
            8,  // bits per component
            bytesPerRow,
            colorSpace,
            bitmapInfo
        );

        if (!context) {
            CGColorSpaceRelease(colorSpace);
            lastError_ = "Failed to create bitmap context";
            return false;
        }

        CGImageRef cgImage = CGBitmapContextCreateImage(context);
        CGContextRelease(context);
        CGColorSpaceRelease(colorSpace);

        if (!cgImage) {
            lastError_ = "Failed to create CGImage";
            return false;
        }

        // Create Vision face detection request
        __block NSError* visionError = nil;
        __block NSArray<VNFaceObservation*>* faceObservations = nil;

        VNDetectFaceRectanglesRequest* request = [[VNDetectFaceRectanglesRequest alloc] initWithCompletionHandler:^(VNRequest* req, NSError* error) {
            if (error) {
                visionError = error;
            } else {
                faceObservations = req.results;
            }
        }];

        // Run the request
        VNImageRequestHandler* handler = [[VNImageRequestHandler alloc] initWithCGImage:cgImage options:@{}];

        NSError* performError = nil;
        BOOL success = [handler performRequests:@[request] error:&performError];

        CGImageRelease(cgImage);

        if (!success || performError) {
            lastError_ = "Vision request failed: " + std::string([[performError localizedDescription] UTF8String]);
            return false;
        }

        if (visionError) {
            lastError_ = "Vision detection error: " + std::string([[visionError localizedDescription] UTF8String]);
            return false;
        }

        // Process results
        if (faceObservations) {
            for (VNFaceObservation* observation in faceObservations) {
                if (observation.confidence >= minConfidence_) {
                    FaceDetection face;
                    CGRect bbox = observation.boundingBox;

                    // Vision uses normalized coordinates with origin at bottom-left
                    // Convert to top-left origin
                    face.boundingBox.x = bbox.origin.x;
                    face.boundingBox.y = 1.0f - bbox.origin.y - bbox.size.height;
                    face.boundingBox.width = bbox.size.width;
                    face.boundingBox.height = bbox.size.height;
                    face.confidence = observation.confidence;

                    faces.push_back(face);
                }
            }
        }
    }

    return true;
}

std::string VisionDetector::getLastError() const {
    return lastError_;
}

} // namespace ofxCv
} // namespace oflike
