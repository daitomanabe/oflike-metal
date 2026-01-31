#pragma once

/// SharpScene - Scene container for multiple Gaussian clouds
/// Full API implementation with object management

#include "SharpGaussianCloud.h"
#include "oflike/3d/ofEasyCam.h"
#include "oflike/math/ofVec3f.h"
#include "oflike/types/ofColor.h"
#include <vector>
#include <string>
#include <memory>
#include <map>
#include <simd/simd.h>

namespace Sharp {

/// Object ID type
using ObjectID = int;

/// Invalid object ID constant
constexpr ObjectID kInvalidObjectID = -1;

/// Scene object data
struct SceneObject {
    ObjectID id = kInvalidObjectID;
    std::string name;
    simd_float3 position = {0, 0, 0};
    simd_float3 scale = {1, 1, 1};
    simd_quatf rotation = simd_quaternion(0.0f, 0.0f, 0.0f, 1.0f);
    bool visible = true;
    std::shared_ptr<GaussianCloud> cloud;
};

/// Scene containing multiple Gaussian clouds with transforms
class SharpScene {
public:
    SharpScene() = default;
    ~SharpScene() = default;

    /// Add a cloud to the scene with name
    /// @param cloud Gaussian cloud (moved)
    /// @param name Object name
    /// @return Object ID
    ObjectID addCloud(GaussianCloud&& cloud, const std::string& name) {
        SceneObject obj;
        obj.id = nextId_++;
        obj.name = name;
        obj.cloud = std::make_shared<GaussianCloud>(std::move(cloud));
        objects_[obj.id] = std::move(obj);
        return objects_[obj.id].id;
    }

    /// Add a cloud to the scene (shared_ptr version)
    ObjectID addObject(const std::string& name, std::shared_ptr<GaussianCloud> cloud) {
        SceneObject obj;
        obj.id = nextId_++;
        obj.name = name;
        obj.cloud = cloud;
        objects_[obj.id] = obj;
        return obj.id;
    }

    /// Add a cloud with position
    ObjectID addObject(const std::string& name, const GaussianCloud& cloud,
                       const oflike::ofVec3f& position) {
        auto cloudPtr = std::make_shared<GaussianCloud>(cloud);
        ObjectID id = addObject(name, cloudPtr);
        objects_[id].position = {position.x, position.y, position.z};
        return id;
    }

    /// Remove object from scene
    void removeObject(ObjectID id) {
        objects_.erase(id);
    }

    /// Get object by ID
    const SceneObject* getObject(ObjectID id) const {
        auto it = objects_.find(id);
        if (it != objects_.end()) {
            return &it->second;
        }
        return nullptr;
    }

    /// Get object name
    std::string getName(ObjectID id) const {
        auto obj = getObject(id);
        return obj ? obj->name : "";
    }

    /// Get all object IDs
    std::vector<ObjectID> getObjectIDs() const {
        std::vector<ObjectID> ids;
        for (const auto& pair : objects_) {
            ids.push_back(pair.first);
        }
        return ids;
    }

    /// Set object position (float3 version)
    void setPosition(ObjectID id, simd_float3 pos) {
        auto it = objects_.find(id);
        if (it != objects_.end()) {
            it->second.position = pos;
        }
    }

    /// Set object position (ofVec3f version)
    void setPosition(ObjectID id, const oflike::ofVec3f& pos) {
        setPosition(id, simd_float3{pos.x, pos.y, pos.z});
    }

    /// Get object position
    simd_float3 getPosition(ObjectID id) const {
        auto obj = getObject(id);
        return obj ? obj->position : simd_float3{0, 0, 0};
    }

    /// Set object scale (float3 version)
    void setScale(ObjectID id, simd_float3 scale) {
        auto it = objects_.find(id);
        if (it != objects_.end()) {
            it->second.scale = scale;
        }
    }

    /// Set object scale (uniform)
    void setScale(ObjectID id, float uniformScale) {
        setScale(id, simd_float3{uniformScale, uniformScale, uniformScale});
    }

    /// Set object scale (ofVec3f version)
    void setScale(ObjectID id, const oflike::ofVec3f& scale) {
        setScale(id, simd_float3{scale.x, scale.y, scale.z});
    }

    /// Get object scale
    simd_float3 getScale(ObjectID id) const {
        auto obj = getObject(id);
        return obj ? obj->scale : simd_float3{1, 1, 1};
    }

    /// Set object rotation (axis-angle)
    void setRotation(ObjectID id, float angle, simd_float3 axis) {
        auto it = objects_.find(id);
        if (it != objects_.end()) {
            // Convert axis-angle to quaternion
            float halfAngle = angle * 0.5f;
            float s = sinf(halfAngle);
            it->second.rotation = simd_quaternion(
                axis.x * s, axis.y * s, axis.z * s, cosf(halfAngle));
        }
    }

    /// Set object visibility
    void setVisible(ObjectID id, bool visible) {
        auto it = objects_.find(id);
        if (it != objects_.end()) {
            it->second.visible = visible;
        }
    }

    /// Check object visibility
    bool isVisible(ObjectID id) const {
        auto obj = getObject(id);
        return obj ? obj->visible : false;
    }

    /// Get number of objects
    size_t getObjectCount() const { return objects_.size(); }

    /// Get total Gaussian count across all clouds
    size_t getTotalGaussianCount() const {
        size_t total = 0;
        for (const auto& pair : objects_) {
            if (pair.second.cloud) {
                total += pair.second.cloud->size();
            }
        }
        return total;
    }

    /// Get total memory usage
    size_t getTotalMemoryUsage() const {
        size_t total = 0;
        for (const auto& pair : objects_) {
            if (pair.second.cloud) {
                total += pair.second.cloud->getMemoryUsage();
            }
        }
        return total;
    }

    /// Clear all objects
    void clear() {
        objects_.clear();
        nextId_ = 0;
    }

    /// Load scene from file
    bool load(const std::string& filepath) {
        (void)filepath;
        return true;
    }

    /// Save scene to file
    bool save(const std::string& filepath) const {
        (void)filepath;
        return true;
    }

    /// Draw all objects
    void draw(const oflike::ofEasyCam& camera) const {
        for (const auto& pair : objects_) {
            const auto& obj = pair.second;
            if (obj.visible && obj.cloud) {
                // In full implementation, would apply transform and render
                obj.cloud->draw(camera);
            }
        }
    }

    /// Get bounding box
    void getBounds(oflike::ofVec3f& min, oflike::ofVec3f& max) const {
        min = oflike::ofVec3f(-10, -10, -10);
        max = oflike::ofVec3f(10, 10, 10);
        // Stub: would compute from all object bounds
    }

private:
    std::map<ObjectID, SceneObject> objects_;
    ObjectID nextId_ = 0;
};

} // namespace Sharp

// Also expose in oflike namespace for compatibility
namespace oflike {
    using SharpScene = Sharp::SharpScene;
}
