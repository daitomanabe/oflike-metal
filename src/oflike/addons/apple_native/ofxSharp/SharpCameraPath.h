#pragma once

/// SharpCameraPath - Animated camera path for video export
/// Stub implementation

#include "oflike/math/ofVec3f.h"
#include "oflike/3d/ofEasyCam.h"
#include <vector>
#include <simd/simd.h>

namespace Sharp {

/// Playback mode for camera path
enum class PlaybackMode {
    Once,
    Loop,
    PingPong
};

/// Keyframe for camera animation
struct SharpCameraKeyframe {
    simd_float3 position = {0, 0, 5};
    simd_float3 target = {0, 0, 0};
    float time = 0.0f;
};

/// Animated camera path
class SharpCameraPath {
public:
    SharpCameraPath() = default;
    ~SharpCameraPath() = default;

    /// Add a keyframe
    void addKeyframe(const SharpCameraKeyframe& keyframe) {
        keyframes_.push_back(keyframe);
    }

    /// Get number of keyframes
    size_t getKeyframeCount() const { return keyframes_.size(); }

    /// Clear all keyframes
    void clear() { keyframes_.clear(); }

    /// Get total duration
    float getDuration() const {
        if (keyframes_.empty()) return duration_;
        return keyframes_.back().time;
    }

    /// Set playback mode
    void setPlaybackMode(PlaybackMode mode) { playbackMode_ = mode; }

    /// Get playback mode
    PlaybackMode getPlaybackMode() const { return playbackMode_; }

    /// Setup an orbit path around a center point
    void setOrbitPath(simd_float3 center, float radius, float duration,
                      simd_float3 upVector, float startAngle) {
        keyframes_.clear();
        duration_ = duration;

        // Create orbit keyframes
        int numKeyframes = 60;
        for (int i = 0; i <= numKeyframes; ++i) {
            float t = (float)i / numKeyframes;
            float angle = startAngle + t * 2.0f * M_PI;

            SharpCameraKeyframe kf;
            kf.position = simd_make_float3(
                center.x + radius * cosf(angle),
                center.y + upVector.y * 0.5f,
                center.z + radius * sinf(angle)
            );
            kf.target = center;
            kf.time = t * duration;
            keyframes_.push_back(kf);
        }
    }

    /// Evaluate camera at time
    void evaluate(float time, simd_float3& position, simd_float3& target) const {
        if (keyframes_.empty()) {
            position = simd_make_float3(0, 0, 5);
            target = simd_make_float3(0, 0, 0);
            return;
        }

        // Find keyframes
        size_t idx = 0;
        for (size_t i = 0; i < keyframes_.size() - 1; ++i) {
            if (time >= keyframes_[i].time && time < keyframes_[i + 1].time) {
                idx = i;
                break;
            }
        }

        // Linear interpolation (simple stub)
        const auto& k0 = keyframes_[idx];
        const auto& k1 = keyframes_[std::min(idx + 1, keyframes_.size() - 1)];

        float t = 0.0f;
        if (k1.time > k0.time) {
            t = (time - k0.time) / (k1.time - k0.time);
        }

        position = k0.position + (k1.position - k0.position) * t;
        target = k0.target + (k1.target - k0.target) * t;
    }

    /// Apply to camera at time
    void applyToCamera(oflike::ofEasyCam& camera, float time) const {
        simd_float3 pos, target;
        evaluate(time, pos, target);
        camera.setPosition(oflike::ofVec3f(pos.x, pos.y, pos.z));
        camera.setTarget(oflike::ofVec3f(target.x, target.y, target.z));
    }

private:
    std::vector<SharpCameraKeyframe> keyframes_;
    PlaybackMode playbackMode_ = PlaybackMode::Once;
    float duration_ = 0.0f;
};

// Type alias
using CameraPath = SharpCameraPath;

} // namespace Sharp

namespace oflike {
    using SharpCameraPath = Sharp::SharpCameraPath;
}
