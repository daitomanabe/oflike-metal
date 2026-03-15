#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

struct FlowState
{
    float posX = 0.0f;  // -1..+1
    float posY = 0.0f;  // -1..+1
    float posZ = 0.0f;  // -1..+1
    float speed = 0.0f; // 0..1 (normalized)
    float headingX = 0.0f;
    float headingY = 0.0f;
    float headingZ = 0.0f;
    float angularVelocity = 0.0f; // normalized (approx)
    float proximity = 0.0f;       // 0..1 (1 = very close in heading direction)
};

struct ImpactEvent
{
    enum class Kind : std::uint8_t
    {
        none = 0,
        container = 1,
        ball = 2,
    };

    float impulse = 0.0f; // impulse magnitude (to be normalized by caller)
    std::int8_t ballA = -1;
    std::int8_t ballB = -1; // -1 for container hits
    Kind kind = Kind::none;
};

struct BallState
{
    float posX = 0.0f;  // -1..+1
    float posY = 0.0f;  // -1..+1
    float posZ = 0.0f;  // -1..+1
    float speed = 0.0f; // 0..1 (normalized)
    bool enabled = false;
};

class PhysicsEngine final
{
public:
    enum class ContainerShape : int
    {
        box = 0,
        sphere = 1,
        tetrahedron = 2,
        octahedron = 3,
    };

    enum class MotionMode : int
    {
        dampedPhysics = 0,
        constantSpeed = 1,
    };

    struct Vec3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        constexpr Vec3() = default;
        constexpr Vec3(float xIn, float yIn, float zIn)
            : x(xIn)
            , y(yIn)
            , z(zIn)
        {
        }

        Vec3& operator+=(const Vec3& other)
        {
            x += other.x;
            y += other.y;
            z += other.z;
            return *this;
        }

        Vec3& operator-=(const Vec3& other)
        {
            x -= other.x;
            y -= other.y;
            z -= other.z;
            return *this;
        }

        Vec3& operator*=(float s)
        {
            x *= s;
            y *= s;
            z *= s;
            return *this;
        }
    };

    static constexpr std::size_t maxImpactEvents = 32;
    static constexpr std::size_t maxBalls = 8;

    void prepare(float halfWidthMeters, float halfHeightMeters, float halfDepthMeters);
    void reset();
    void setBallCount(int count);

    void setMotionMode(MotionMode mode, float cruiseSpeedMetersPerSec);
    [[nodiscard]] MotionMode getMotionMode() const noexcept { return motionMode; }
    [[nodiscard]] float getCruiseSpeedMetersPerSec() const noexcept { return cruiseSpeedMetersPerSec; }

    void setContainerShape(ContainerShape shape) noexcept { containerShape = shape; }
    [[nodiscard]] ContainerShape getContainerShape() const noexcept { return containerShape; }

    void setSceneParams(float gravityX,
                        float gravityY,
                        float gravityZ,
                        float restitution,
                        float friction,
                        float linearDamping,
                        float angularDamping);

    void step(float dtSeconds, float impactImpulseThreshold, float impactCooldownSeconds);

    [[nodiscard]] FlowState getFlow(float speedRef, float angularVelRef, float proximityMaxMeters) const;
    [[nodiscard]] FlowState getFlowForBallIndex(int ballIndex, float speedRef, float angularVelRef, float proximityMaxMeters) const;
    [[nodiscard]] std::array<BallState, maxBalls> getBallStates(float speedRef, int* outDriverIndex = nullptr) const;

    [[nodiscard]] const std::array<ImpactEvent, maxImpactEvents>& getImpactEvents() const noexcept { return impactEvents; }
    [[nodiscard]] std::size_t getImpactEventCount() const noexcept { return impactEventCount; }

    [[nodiscard]] float getHalfWidthMeters() const noexcept { return halfWidth; }
    [[nodiscard]] float getHalfHeightMeters() const noexcept { return halfHeight; }
    [[nodiscard]] float getHalfDepthMeters() const noexcept { return halfDepth; }

private:
    struct Plane
    {
        Vec3 n {};
        float d = 0.0f;
    };

    void handleWallCollisions(int ballIndex, float restitution, float friction);
    void handleSphereContainerCollisions(int ballIndex, float restitution, float friction);
    void handleConvexPlaneContainerCollisions(int ballIndex, const Plane* planes, std::size_t planeCount, float restitution, float friction);
    void handleBallCollisions(float restitution, float friction);
    void enforceCruiseSpeed(std::size_t ballIndex);
    std::uint32_t nextRandU32();
    float nextRandFloat01();
    Vec3 randomUnitVector();

    float halfWidth = 1.0f;
    float halfHeight = 1.0f;
    float halfDepth = 1.0f;

    int ballCount = 1;

    ContainerShape containerShape = ContainerShape::box;
    MotionMode motionMode = MotionMode::dampedPhysics;
    float cruiseSpeedMetersPerSec = 2.5f;

    std::uint32_t rngState = 0x9E3779B9u;

    float gravityX = 0.0f;
    float gravityY = -8.0f;
    float gravityZ = 0.0f;

    float pendingRestitution = 0.9f;
    float pendingFriction = 0.2f;
    float pendingLinearDamping = 0.0f;
    float pendingAngularDamping = 0.0f;

    float ballRadius = 0.08f;

    float impactThreshold = 0.0f;
    float impactCooldownRemaining = 0.0f;
    float impactCooldownSeconds = 0.0f;

    std::array<Vec3, maxBalls> ballPos {};
    std::array<Vec3, maxBalls> ballVel {};
    std::array<float, maxBalls> ballAngularVel {};
    std::array<bool, maxBalls> ballEnabled {};

    std::array<ImpactEvent, maxImpactEvents> impactEvents {};
    std::size_t impactEventCount = 0;
};
