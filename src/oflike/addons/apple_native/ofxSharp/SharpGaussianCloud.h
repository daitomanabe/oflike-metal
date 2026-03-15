#pragma once

/// SharpGaussianCloud - Collection of 3D Gaussian splats
/// Stub implementation

#include "SharpGaussian.h"
#include "oflike/3d/ofEasyCam.h"
#include <vector>
#include <string>

namespace Sharp {

/// Collection of Gaussian splats
class GaussianCloud {
public:
    GaussianCloud() = default;
    ~GaussianCloud() = default;
    GaussianCloud(const GaussianCloud&) = default;
    GaussianCloud& operator=(const GaussianCloud&) = default;
    GaussianCloud(GaussianCloud&&) = default;
    GaussianCloud& operator=(GaussianCloud&&) = default;

    /// Get number of Gaussians
    size_t size() const { return gaussians_.size(); }

    /// Check if cloud is empty
    bool empty() const { return gaussians_.empty(); }

    /// Add a Gaussian
    void addGaussian(const Gaussian& g) { gaussians_.push_back(g); }

    /// Clear all Gaussians
    void clear() { gaussians_.clear(); }

    /// Get Gaussian at index
    const Gaussian& getGaussian(size_t index) const { return gaussians_[index]; }

    /// Create from array of Gaussians
    bool fromGaussians(const Gaussian* data, size_t count) {
        if (!data || count == 0) return false;
        gaussians_.assign(data, data + count);
        return true;
    }

    /// Load from PLY file
    bool loadPLY(const std::string& filepath) {
        (void)filepath;
        return true;
    }

    /// Save to PLY file
    bool savePLY(const std::string& filepath) const {
        (void)filepath;
        return true;
    }

    /// Draw the cloud
    void draw(const oflike::ofEasyCam& camera) const {
        (void)camera;
        // Stub: would render with Metal
    }

    /// Get estimated memory usage
    size_t getMemoryUsage() const {
        return gaussians_.size() * sizeof(Gaussian);
    }

private:
    std::vector<Gaussian> gaussians_;
};

} // namespace Sharp

namespace oflike {
    using SharpGaussianCloud = Sharp::GaussianCloud;
}
