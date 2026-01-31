#pragma once

/// ofxOpenCv - Computer Vision using Apple Vision.framework
/// Compatible with openFrameworks ofxOpenCv addon API style
/// Uses native Vision.framework for face detection

#include "../../image/ofPixels.h"
#include <string>
#include <vector>

namespace oflike {
namespace ofxCv {

/// Bounding box for detections
struct BoundingBox {
    float x = 0.0f;       // Normalized [0,1]
    float y = 0.0f;       // Normalized [0,1]
    float width = 0.0f;   // Normalized [0,1]
    float height = 0.0f;  // Normalized [0,1]
};

/// Face detection result
struct FaceDetection {
    BoundingBox boundingBox;
    float confidence = 0.0f;  // [0,1]
};

/// Vision-based detector using Apple Vision.framework
class VisionDetector {
public:
    VisionDetector();
    ~VisionDetector();

    /// Set minimum confidence threshold for detections
    /// @param confidence Value between 0.0 and 1.0
    void setMinimumConfidence(float confidence);

    /// Detect faces in an image
    /// @param pixels Input image pixels (RGB or RGBA)
    /// @param faces Output vector of detected faces
    /// @return true if detection succeeded (even if no faces found)
    bool detectFaces(const ofPixels& pixels, std::vector<FaceDetection>& faces);

    /// Get last error message
    std::string getLastError() const;

private:
    class Impl;
    Impl* impl_;
    float minConfidence_ = 0.5f;
    std::string lastError_;
};

} // namespace ofxCv
} // namespace oflike
