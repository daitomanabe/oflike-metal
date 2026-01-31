#pragma once

/// ofxSharp - 3D Gaussian Splatting from single images
/// Uses Neural Engine for fast inference
/// Stub implementation - full implementation requires Metal compute shaders

#include "oflike/3d/ofEasyCam.h"
#include "oflike/image/ofImage.h"
#include <string>
#include <functional>

namespace oflike {

/// Render statistics for Gaussian splatting
struct SharpRenderStats {
    int visibleSplatCount = 0;
    float gpuTimeMs = 0.0f;
    int totalSplatCount = 0;
};

/// ofxSharp - 3D Gaussian Splatting engine
class ofxSharp {
public:
    ofxSharp() = default;
    ~ofxSharp() = default;

    /// Initialize the Sharp engine
    /// @return true if initialization succeeded
    bool setup() {
        initialized_ = true;
        return true;
    }

    /// Check if Neural Engine is being used
    bool isUsingNeuralEngine() const { return true; }

    /// Check if currently generating
    bool isGenerating() const { return generating_; }

    /// Check if a cloud is ready
    bool hasCloud() const { return hasCloud_; }

    /// Get number of Gaussians in the cloud
    int getGaussianCount() const { return gaussianCount_; }

    /// Get last inference time in milliseconds
    float getLastInferenceTime() const { return lastInferenceTime_; }

    /// Get last error message
    std::string getLastError() const { return lastError_; }

    /// Get render statistics
    const SharpRenderStats& getRenderStats() const { return renderStats_; }

    /// Generate 3D cloud from image asynchronously
    /// @param image Source image
    /// @param callback Completion callback
    void generateFromImageAsync(const ofImage& image, std::function<void(bool)> callback) {
        (void)image;
        generating_ = true;
        // Stub: simulate async completion
        hasCloud_ = true;
        gaussianCount_ = 10000;
        lastInferenceTime_ = 150.0f;
        generating_ = false;
        renderStats_.totalSplatCount = gaussianCount_;
        renderStats_.visibleSplatCount = gaussianCount_;
        if (callback) callback(true);
    }

    /// Draw the Gaussian cloud
    void drawCloud(const ofEasyCam& camera) {
        (void)camera;
        // Stub: would render Gaussians with Metal
    }

    /// Save cloud to PLY file
    bool saveCloud(const std::string& filepath) {
        (void)filepath;
        return true;
    }

    /// Load cloud from PLY file
    bool loadCloud(const std::string& filepath) {
        (void)filepath;
        hasCloud_ = true;
        gaussianCount_ = 5000;
        return true;
    }

    /// Set splat scale
    void setSplatScale(float scale) { splatScale_ = scale; }

    /// Set opacity scale
    void setOpacityScale(float scale) { opacityScale_ = scale; }

    /// Enable/disable depth sorting
    void setDepthSortEnabled(bool enabled) { depthSort_ = enabled; }

    /// Enable/disable anti-aliasing
    void setAntiAliasingEnabled(bool enabled) { antiAliasing_ = enabled; }

    /// Set maximum spherical harmonics degree
    void setMaxSHDegree(int degree) { shDegree_ = degree; }

    /// Reset transform to identity
    void resetTransform() {}

private:
    bool initialized_ = false;
    bool generating_ = false;
    bool hasCloud_ = false;
    int gaussianCount_ = 0;
    float lastInferenceTime_ = 0.0f;
    std::string lastError_;
    SharpRenderStats renderStats_;

    float splatScale_ = 1.0f;
    float opacityScale_ = 1.0f;
    bool depthSort_ = true;
    bool antiAliasing_ = true;
    int shDegree_ = 3;
};

} // namespace oflike
