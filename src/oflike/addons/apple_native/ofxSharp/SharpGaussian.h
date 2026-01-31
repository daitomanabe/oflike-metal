#pragma once

/// SharpGaussian - Single 3D Gaussian splat data
/// Stub implementation with simd types for Metal compatibility

#include "oflike/math/ofVec3f.h"
#include "oflike/types/ofColor.h"
#include <simd/simd.h>

namespace Sharp {

/// Single Gaussian splat data with simd types
struct Gaussian {
    simd_float3 position = {0, 0, 0};
    simd_float3 color = {1, 1, 1};
    float opacity = 1.0f;
    simd_float3 scale = {0.1f, 0.1f, 0.1f};
    simd_quatf rotation = simd_quaternion(0.0f, 0.0f, 0.0f, 1.0f);
    float sh_coefficients[48] = {0};  // Spherical harmonics
};

} // namespace Sharp

namespace oflike {

/// Type alias for backward compatibility
using SharpGaussian = Sharp::Gaussian;

} // namespace oflike
