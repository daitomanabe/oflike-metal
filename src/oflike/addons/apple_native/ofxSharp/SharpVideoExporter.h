#pragma once

/// SharpVideoExporter - Video export for Gaussian splatting scenes
/// Stub implementation with full API

#include "SharpScene.h"
#include "SharpCameraPath.h"
#include <string>
#include <functional>

namespace Sharp {

/// Video codec options
enum class VideoCodec {
    H264,
    H265,
    ProRes422,
    ProRes4444
};

/// Video resolution presets
enum class VideoResolution {
    HD_720p,
    HD_1080p,
    QHD_1440p,
    UHD_4K
};

/// Video quality presets
enum class VideoQuality {
    Low,
    Medium,
    High,
    Lossless
};

/// Video export settings
struct VideoExportSettings {
    VideoCodec codec = VideoCodec::H265;
    VideoResolution resolution = VideoResolution::HD_1080p;
    VideoQuality quality = VideoQuality::High;
    int framerate = 30;
    bool useHardwareAcceleration = true;

    // Legacy width/height (computed from resolution)
    int width = 1920;
    int height = 1080;
    float duration = 10.0f;
};

/// Video exporter for Gaussian scenes
class VideoExporter {
public:
    using ProgressCallback = std::function<void(float, size_t, size_t)>;

    VideoExporter() = default;
    ~VideoExporter() = default;

    /// Setup exporter with settings
    bool setup(const VideoExportSettings& settings) {
        settings_ = settings;
        lastError_.clear();
        return true;
    }

    /// Set video settings
    void setSettings(const VideoExportSettings& settings) {
        settings_ = settings;
    }

    /// Get current settings
    const VideoExportSettings& getSettings() const { return settings_; }

    /// Set the scene to render
    void setScene(std::shared_ptr<SharpScene> scene) {
        scene_ = scene;
    }

    /// Set the camera path
    void setCameraPath(std::shared_ptr<SharpCameraPath> path) {
        cameraPath_ = path;
    }

    /// Set progress callback
    void setProgressCallback(ProgressCallback callback) {
        progressCallback_ = callback;
    }

    /// Set expected total frames
    void setExpectedTotalFrames(size_t frames) {
        totalFrames_ = frames;
    }

    /// Export scene with camera path (convenience method)
    bool exportScene(SharpScene& scene, SharpCameraPath& cameraPath,
                     const std::string& filepath, const VideoExportSettings& settings) {
        (void)scene;
        (void)cameraPath;
        (void)filepath;
        (void)settings;

        // Stub: simulate progress
        if (progressCallback_) {
            for (size_t i = 0; i <= totalFrames_; ++i) {
                float progress = (float)i / totalFrames_;
                progressCallback_(progress, i, totalFrames_);
                encodedFrames_ = i;
                progress_ = progress;
            }
        }
        return true;
    }

    /// Start async export to file
    void exportAsync(const std::string& filepath,
                     std::function<void(float)> progressCallback,
                     std::function<void(bool)> completionCallback) {
        (void)filepath;

        if (progressCallback) {
            progressCallback(0.0f);
            progressCallback(0.5f);
            progressCallback(1.0f);
        }
        if (completionCallback) {
            completionCallback(true);
        }
    }

    /// Check if export is in progress
    bool isExporting() const { return exporting_; }

    /// Get current progress [0,1]
    float getProgress() const { return progress_; }

    /// Get encoded frame count
    size_t getEncodedFrameCount() const { return encodedFrames_; }

    /// Get encoding speed in fps
    float getEncodingSpeed() const { return 30.0f; }

    /// Get estimated time remaining in seconds
    float getEstimatedTimeRemaining() const {
        if (progress_ <= 0) return 0;
        float elapsed = 1.0f; // stub
        return elapsed * (1.0f - progress_) / progress_;
    }

    /// Get estimated file size in bytes
    size_t getEstimatedFileSize() const {
        return totalFrames_ * 50000; // ~50KB per frame estimate
    }

    /// Get last error message
    const std::string& getLastError() const { return lastError_; }

    /// Cancel export
    void cancelExport() { cancelled_ = true; }
    void cancel() { cancelled_ = true; }

    /// Get file extension for codec
    static std::string getFileExtension(VideoCodec codec) {
        switch (codec) {
            case VideoCodec::H264:
            case VideoCodec::H265:
                return ".mp4";
            case VideoCodec::ProRes422:
            case VideoCodec::ProRes4444:
                return ".mov";
        }
        return ".mp4";
    }

private:
    VideoExportSettings settings_;
    std::shared_ptr<SharpScene> scene_;
    std::shared_ptr<SharpCameraPath> cameraPath_;
    ProgressCallback progressCallback_;
    bool exporting_ = false;
    float progress_ = 0.0f;
    bool cancelled_ = false;
    size_t encodedFrames_ = 0;
    size_t totalFrames_ = 0;
    std::string lastError_;
};

} // namespace Sharp

namespace oflike {
    using SharpVideoExportSettings = Sharp::VideoExportSettings;
    using SharpVideoExporter = Sharp::VideoExporter;
}
