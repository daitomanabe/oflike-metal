#include "Physics/PhysicsEngine.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cmath>
#include <limits>

namespace
{
constexpr float twoPi = 6.28318530717958647692f;

float clampf(float v, float lo, float hi)
{
    return std::max(lo, std::min(hi, v));
}

float safeDiv(float num, float denom, float fallback)
{
    return std::abs(denom) > 1.0e-7f ? (num / denom) : fallback;
}

std::uint32_t seedFromTime()
{
    const auto now = static_cast<std::uint64_t>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());

    std::uint64_t x = now ^ (now >> 33);
    x *= 0xff51afd7ed558ccdULL;
    x ^= (x >> 33);
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= (x >> 33);

    return static_cast<std::uint32_t>(x) ^ static_cast<std::uint32_t>(x >> 32);
}
} // namespace

static PhysicsEngine::Vec3 operator-(PhysicsEngine::Vec3 a, const PhysicsEngine::Vec3& b)
{
    a -= b;
    return a;
}

static PhysicsEngine::Vec3 operator*(PhysicsEngine::Vec3 a, float s)
{
    a *= s;
    return a;
}

static float dot(const PhysicsEngine::Vec3& a, const PhysicsEngine::Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static float lengthSq(const PhysicsEngine::Vec3& v)
{
    return dot(v, v);
}

static float length(const PhysicsEngine::Vec3& v)
{
    return std::sqrt(lengthSq(v));
}

void PhysicsEngine::prepare(float halfWidthMeters, float halfHeightMeters, float halfDepthMeters)
{
    halfWidth = std::max(0.1f, halfWidthMeters);
    halfHeight = std::max(0.1f, halfHeightMeters);
    halfDepth = std::max(0.1f, halfDepthMeters);

    rngState ^= seedFromTime();
    if (rngState == 0u)
        rngState = 0xA341316Cu;

    reset();
}

void PhysicsEngine::reset()
{
    impactCooldownRemaining = 0.0f;
    impactEventCount = 0;

    const int count = std::max(1, std::min(ballCount, static_cast<int>(maxBalls)));

    for (std::size_t i = 0; i < maxBalls; ++i)
    {
        const bool enabled = static_cast<int>(i) < count;
        ballEnabled[i] = enabled;

        if (!enabled)
        {
            ballPos[i] = Vec3 {};
            ballVel[i] = Vec3 {};
            ballAngularVel[i] = 0.0f;
            continue;
        }

        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        // Default spawn near the centre; avoid exact overlap when N>1.
        if (count > 1)
        {
            const float radius = ballRadius * 3.0f;
            const float angle = twoPi * (static_cast<float>(i) / static_cast<float>(count));
            x = std::cos(angle) * radius;
            z = std::sin(angle) * radius;
        }

        ballPos[i] = Vec3(x, y, z);

        const Vec3 dir = randomUnitVector();
        const float baseSpeed = (motionMode == MotionMode::constantSpeed) ? std::max(0.001f, cruiseSpeedMetersPerSec)
                                                                          : (2.0f + 0.4f * static_cast<float>(i));
        ballVel[i] = dir * baseSpeed;
        ballAngularVel[i] = 0.0f;

        if (motionMode == MotionMode::constantSpeed)
            enforceCruiseSpeed(i);
    }
}

void PhysicsEngine::setBallCount(int count)
{
    const int clamped = std::max(1, std::min(count, static_cast<int>(maxBalls)));
    if (clamped == ballCount)
        return;

    ballCount = clamped;
    reset();
}

void PhysicsEngine::setSceneParams(float gravityXIn,
                                  float gravityYIn,
                                  float gravityZIn,
                                  float restitution,
                                  float friction,
                                  float linearDamping,
                                  float angularDamping)
{
    gravityX = clampf(gravityXIn, -50.0f, 50.0f);
    gravityY = clampf(gravityYIn, -50.0f, 50.0f);
    gravityZ = clampf(gravityZIn, -50.0f, 50.0f);

    pendingRestitution = clampf(restitution, 0.0f, 1.0f);
    pendingFriction = clampf(friction, 0.0f, 1.0f);
    pendingLinearDamping = clampf(linearDamping, 0.0f, 10.0f);
    pendingAngularDamping = clampf(angularDamping, 0.0f, 10.0f);
}

void PhysicsEngine::setMotionMode(MotionMode mode, float cruiseSpeedMetersPerSecIn)
{
    motionMode = mode;
    cruiseSpeedMetersPerSec = std::max(0.0f, cruiseSpeedMetersPerSecIn);

    if (motionMode == MotionMode::constantSpeed)
    {
        for (std::size_t i = 0; i < maxBalls; ++i)
            enforceCruiseSpeed(i);
    }
}

std::uint32_t PhysicsEngine::nextRandU32()
{
    // xorshift32
    std::uint32_t x = rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rngState = x;
    return x;
}

float PhysicsEngine::nextRandFloat01()
{
    const std::uint32_t r = nextRandU32();
    // 24-bit mantissa-ish: [0,1)
    return static_cast<float>(r & 0x00FFFFFFu) * (1.0f / 16777216.0f);
}

PhysicsEngine::Vec3 PhysicsEngine::randomUnitVector()
{
    // Uniform direction on a sphere.
    const float u = nextRandFloat01();
    const float v = nextRandFloat01();

    const float theta = twoPi * u;
    const float z = (2.0f * v) - 1.0f;
    const float r = std::sqrt(std::max(0.0f, 1.0f - (z * z)));

    return Vec3(std::cos(theta) * r, std::sin(theta) * r, z);
}

void PhysicsEngine::step(float dtSeconds, float impactImpulseThreshold, float impactCooldownSecondsIn)
{
    const float dt = std::max(0.0f, dtSeconds);

    impactThreshold = std::max(0.0f, impactImpulseThreshold);
    impactCooldownSeconds = std::max(0.0f, impactCooldownSecondsIn);
    impactCooldownRemaining = std::max(0.0f, impactCooldownRemaining - dt);
    impactEventCount = 0;

    if (dt <= 0.0f)
        return;

    const bool constant = (motionMode == MotionMode::constantSpeed);

    const float e = constant ? 1.0f : pendingRestitution;
    const float mu = constant ? 0.0f : pendingFriction;

    const Vec3 g = constant ? Vec3(0.0f, 0.0f, 0.0f) : Vec3(gravityX, gravityY, gravityZ);
    const float velDamping = constant ? 1.0f : std::exp(-pendingLinearDamping * dt);
    const float angDamping = constant ? 1.0f : std::exp(-pendingAngularDamping * dt);

    const float minHalf = std::min(halfWidth, std::min(halfHeight, halfDepth));
    const float invSqrt3 = 1.0f / std::sqrt(3.0f);

    std::array<Plane, 4> tetraPlanes {};
    std::array<Plane, 8> octaPlanes {};

    if (containerShape == ContainerShape::tetrahedron || containerShape == ContainerShape::octahedron)
    {
        const float dPlane = minHalf * invSqrt3;
        const auto makePlane = [&](float x, float y, float z) -> Plane
        {
            const Vec3 n = Vec3(x, y, z) * invSqrt3;
            return Plane { n, dPlane };
        };

        tetraPlanes = {
            makePlane(+1.0f, +1.0f, +1.0f),
            makePlane(-1.0f, -1.0f, +1.0f),
            makePlane(-1.0f, +1.0f, -1.0f),
            makePlane(+1.0f, -1.0f, -1.0f),
        };

        octaPlanes = {
            makePlane(+1.0f, +1.0f, +1.0f),
            makePlane(+1.0f, +1.0f, -1.0f),
            makePlane(+1.0f, -1.0f, +1.0f),
            makePlane(+1.0f, -1.0f, -1.0f),
            makePlane(-1.0f, +1.0f, +1.0f),
            makePlane(-1.0f, +1.0f, -1.0f),
            makePlane(-1.0f, -1.0f, +1.0f),
            makePlane(-1.0f, -1.0f, -1.0f),
        };
    }

    for (std::size_t i = 0; i < maxBalls; ++i)
    {
        if (!ballEnabled[i])
            continue;

        if (constant)
            enforceCruiseSpeed(i);

        ballVel[i] += g * dt;
        ballVel[i] *= velDamping;

        ballAngularVel[i] *= angDamping;

        ballPos[i] += ballVel[i] * dt;

        switch (containerShape)
        {
            case ContainerShape::box:
                handleWallCollisions(static_cast<int>(i), e, mu);
                break;
            case ContainerShape::sphere:
                handleSphereContainerCollisions(static_cast<int>(i), e, mu);
                break;
            case ContainerShape::tetrahedron:
                handleConvexPlaneContainerCollisions(static_cast<int>(i), tetraPlanes.data(), tetraPlanes.size(), e, mu);
                break;
            case ContainerShape::octahedron:
                handleConvexPlaneContainerCollisions(static_cast<int>(i), octaPlanes.data(), octaPlanes.size(), e, mu);
                break;
        }
    }

    handleBallCollisions(e, mu);

    if (constant)
    {
        for (std::size_t i = 0; i < maxBalls; ++i)
            enforceCruiseSpeed(i);
    }
}

void PhysicsEngine::handleWallCollisions(int ballIndex, float restitution, float friction)
{
    const auto i = static_cast<std::size_t>(ballIndex);
    auto& p = ballPos[i];
    auto& v = ballVel[i];

    const float r = ballRadius;
    const float e = clampf(restitution, 0.0f, 1.0f);
    const float mu = clampf(friction, 0.0f, 1.0f);

    auto registerImpact = [&](float impulseMag)
    {
        if (impactCooldownRemaining > 0.0f)
            return;

        if (impulseMag < impactThreshold)
            return;

        if (impactEventCount >= maxImpactEvents)
            return;

        impactEvents[impactEventCount++] = ImpactEvent { impulseMag,
                                                         static_cast<std::int8_t>(ballIndex),
                                                         -1,
                                                         ImpactEvent::Kind::container };
        impactCooldownRemaining = impactCooldownSeconds;
    };

    auto collideAxis = [&](float& coord, float& vel, float lo, float hi, float& t0, float& t1)
    {
        if (coord - r < lo)
        {
            coord = lo + r;
            if (vel < 0.0f)
            {
                const float pre = vel;
                vel = -vel * e;
                registerImpact(std::abs(vel - pre));
                t0 *= (1.0f - mu);
                t1 *= (1.0f - mu);
            }
        }
        else if (coord + r > hi)
        {
            coord = hi - r;
            if (vel > 0.0f)
            {
                const float pre = vel;
                vel = -vel * e;
                registerImpact(std::abs(vel - pre));
                t0 *= (1.0f - mu);
                t1 *= (1.0f - mu);
            }
        }
    };

    collideAxis(p.x, v.x, -halfWidth, +halfWidth, v.y, v.z);
    collideAxis(p.y, v.y, -halfHeight, +halfHeight, v.x, v.z);
    collideAxis(p.z, v.z, -halfDepth, +halfDepth, v.x, v.y);
}

void PhysicsEngine::handleSphereContainerCollisions(int ballIndex, float restitution, float friction)
{
    const auto i = static_cast<std::size_t>(ballIndex);
    auto& p = ballPos[i];
    auto& v = ballVel[i];

    const float e = clampf(restitution, 0.0f, 1.0f);
    const float mu = clampf(friction, 0.0f, 1.0f);

    const float minHalf = std::min(halfWidth, std::min(halfHeight, halfDepth));
    const float maxRadius = std::max(0.001f, minHalf - ballRadius);

    auto registerImpact = [&](float impulseMag)
    {
        if (impactCooldownRemaining > 0.0f)
            return;

        if (impulseMag < impactThreshold)
            return;

        if (impactEventCount >= maxImpactEvents)
            return;

        impactEvents[impactEventCount++] = ImpactEvent { impulseMag,
                                                         static_cast<std::int8_t>(ballIndex),
                                                         -1,
                                                         ImpactEvent::Kind::container };
        impactCooldownRemaining = impactCooldownSeconds;
    };

    const float dist = length(p);
    if (dist <= maxRadius)
        return;

    const float invDist = 1.0f / std::max(1.0e-6f, dist);
    const Vec3 n = p * invDist; // outward

    p = n * maxRadius;

    const float vn = dot(v, n);
    if (vn <= 0.0f)
        return;

    const Vec3 pre = v;
    v -= n * ((1.0f + e) * vn);

    if (mu > 0.0f)
    {
        const float postN = dot(v, n);
        const Vec3 tangent = v - n * postN;
        v -= tangent * mu;
    }

    registerImpact(length(v - pre));
}

void PhysicsEngine::handleConvexPlaneContainerCollisions(int ballIndex,
                                                        const Plane* planes,
                                                        std::size_t planeCount,
                                                        float restitution,
                                                        float friction)
{
    if (planes == nullptr || planeCount == 0)
        return;

    const auto i = static_cast<std::size_t>(ballIndex);
    auto& p = ballPos[i];
    auto& v = ballVel[i];

    const float r = ballRadius;
    const float e = clampf(restitution, 0.0f, 1.0f);
    const float mu = clampf(friction, 0.0f, 1.0f);

    auto registerImpact = [&](float impulseMag)
    {
        if (impactCooldownRemaining > 0.0f)
            return;

        if (impulseMag < impactThreshold)
            return;

        if (impactEventCount >= maxImpactEvents)
            return;

        impactEvents[impactEventCount++] = ImpactEvent { impulseMag,
                                                         static_cast<std::int8_t>(ballIndex),
                                                         -1,
                                                         ImpactEvent::Kind::container };
        impactCooldownRemaining = impactCooldownSeconds;
    };

    auto collidePlane = [&](const Plane& plane)
    {
        const float dist = dot(plane.n, p) - plane.d;
        const float violation = dist + r;
        if (violation <= 0.0f)
            return;

        p -= plane.n * violation;

        const float vn = dot(v, plane.n);
        if (vn <= 0.0f)
            return;

        const Vec3 pre = v;
        v -= plane.n * ((1.0f + e) * vn);

        if (mu > 0.0f)
        {
            const float postN = dot(v, plane.n);
            const Vec3 tangent = v - plane.n * postN;
            v -= tangent * mu;
        }

        registerImpact(length(v - pre));
    };

    // Iterate a couple of times to resolve corner penetrations.
    for (int iter = 0; iter < 2; ++iter)
    {
        for (std::size_t pIndex = 0; pIndex < planeCount; ++pIndex)
            collidePlane(planes[pIndex]);
    }
}

void PhysicsEngine::handleBallCollisions(float restitution, float friction)
{
    const float r = ballRadius;
    const float minDist = 2.0f * r;
    const float minDistSq = minDist * minDist;

    const float e = clampf(restitution, 0.0f, 1.0f);
    const float mu = clampf(friction, 0.0f, 1.0f);

    for (std::size_t i = 0; i < maxBalls; ++i)
    {
        if (!ballEnabled[i])
            continue;

        for (std::size_t j = i + 1; j < maxBalls; ++j)
        {
            if (!ballEnabled[j])
                continue;

            auto& pi = ballPos[i];
            auto& pj = ballPos[j];
            auto& vi = ballVel[i];
            auto& vj = ballVel[j];

            const Vec3 delta = pj - pi;
            const float d2 = lengthSq(delta);
            if (d2 >= minDistSq)
                continue;

            float dist = std::sqrt(std::max(1.0e-8f, d2));
            Vec3 n = delta * (1.0f / dist);

            const float penetration = minDist - dist;
            pi -= n * (penetration * 0.5f);
            pj += n * (penetration * 0.5f);

            const Vec3 rv = vj - vi;
            const float velAlongNormal = dot(rv, n);
            if (velAlongNormal > 0.0f)
                continue;

            const float jImpulse = -(1.0f + e) * velAlongNormal * 0.5f; // masses are 1
            const Vec3 impulse = n * jImpulse;
            vi -= impulse;
            vj += impulse;

            Vec3 tangent = rv - n * velAlongNormal;
            const float tangLen = length(tangent);
            if (tangLen > 1.0e-6f)
            {
                tangent *= (1.0f / tangLen);
                const float jt = -dot(rv, tangent) * 0.5f;
                const float jtClamped = clampf(jt, -jImpulse * mu, jImpulse * mu);
                const Vec3 frictionImpulse = tangent * jtClamped;
                vi -= frictionImpulse;
                vj += frictionImpulse;

                // crude spin proxy
                ballAngularVel[i] += jtClamped * 0.15f;
                ballAngularVel[j] -= jtClamped * 0.15f;
            }

            if (impactCooldownRemaining <= 0.0f && jImpulse >= impactThreshold && impactEventCount < maxImpactEvents)
            {
                impactEvents[impactEventCount++] = ImpactEvent { jImpulse,
                                                                 static_cast<std::int8_t>(i),
                                                                 static_cast<std::int8_t>(j),
                                                                 ImpactEvent::Kind::ball };
                impactCooldownRemaining = impactCooldownSeconds;
            }
        }
    }
}

void PhysicsEngine::enforceCruiseSpeed(std::size_t ballIndex)
{
    if (ballIndex >= maxBalls)
        return;

    if (!ballEnabled[ballIndex])
        return;

    const float target = std::max(0.001f, cruiseSpeedMetersPerSec);

    const float v2 = lengthSq(ballVel[ballIndex]);
    if (v2 <= 1.0e-9f)
    {
        ballVel[ballIndex] = randomUnitVector() * target;
        return;
    }

    const float invLen = 1.0f / std::sqrt(v2);
    ballVel[ballIndex] *= (target * invLen);
}

FlowState PhysicsEngine::getFlow(float speedRef, float angularVelRef, float proximityMaxMeters) const
{
    int driverIndex = -1;
    float bestSpeed = -1.0f;

    for (std::size_t i = 0; i < maxBalls; ++i)
    {
        if (!ballEnabled[i])
            continue;

        const float s = length(ballVel[i]);
        if (s > bestSpeed)
        {
            bestSpeed = s;
            driverIndex = static_cast<int>(i);
        }
    }

    return getFlowForBallIndex(driverIndex, speedRef, angularVelRef, proximityMaxMeters);
}

FlowState PhysicsEngine::getFlowForBallIndex(int ballIndex, float speedRef, float angularVelRef, float proximityMaxMeters) const
{
    FlowState flow {};

    if (ballIndex < 0 || ballIndex >= static_cast<int>(maxBalls))
        return flow;

    const auto i = static_cast<std::size_t>(ballIndex);
    if (!ballEnabled[i])
        return flow;

    const auto pos = ballPos[i];
    flow.posX = clampf(safeDiv(pos.x, halfWidth, 0.0f), -1.0f, 1.0f);
    flow.posY = clampf(safeDiv(pos.y, halfHeight, 0.0f), -1.0f, 1.0f);
    flow.posZ = clampf(safeDiv(pos.z, halfDepth, 0.0f), -1.0f, 1.0f);

    const auto vel = ballVel[i];
    const float speed = length(vel);
    const float safeSpeedRef = std::max(0.001f, speedRef);
    flow.speed = clampf(speed / safeSpeedRef, 0.0f, 1.0f);

    Vec3 headingDir(0.0f, -1.0f, 0.0f);
    if (speed > 1.0e-6f)
    {
        headingDir = vel * (1.0f / speed);
        flow.headingX = headingDir.x;
        flow.headingY = headingDir.y;
        flow.headingZ = headingDir.z;
    }

    const float safeAngRef = std::max(0.001f, angularVelRef);
    flow.angularVelocity = clampf(ballAngularVel[i] / safeAngRef, -1.0f, 1.0f);

    const float proxMax = std::max(0.0f, proximityMaxMeters);
    if (proxMax > 0.0f && speed > 1.0e-6f)
    {
        const Vec3 p = pos;
        const Vec3 d = headingDir; // unit direction

        float bestT = std::numeric_limits<float>::max();

        switch (containerShape)
        {
            case ContainerShape::box:
            {
                auto testAxis = [&](float coord, float dir, float halfExtent)
                {
                    if (std::abs(dir) <= 1.0e-7f)
                        return;

                    const float bound = (dir > 0.0f) ? (halfExtent - ballRadius) : (-halfExtent + ballRadius);
                    const float t = (bound - coord) / dir;
                    if (t > 0.0f)
                        bestT = std::min(bestT, t);
                };

                testAxis(p.x, d.x, halfWidth);
                testAxis(p.y, d.y, halfHeight);
                testAxis(p.z, d.z, halfDepth);
            }
            break;

            case ContainerShape::sphere:
            {
                const float minHalf = std::min(halfWidth, std::min(halfHeight, halfDepth));
                const float r = std::max(0.001f, minHalf - ballRadius);

                const float b = dot(p, d);
                const float c = lengthSq(p) - (r * r);
                const float disc = (b * b) - c;

                if (disc >= 0.0f)
                {
                    const float t = -b + std::sqrt(disc);
                    if (t > 0.0f)
                        bestT = std::min(bestT, t);
                }
            }
            break;

            case ContainerShape::tetrahedron:
            case ContainerShape::octahedron:
            {
                const float minHalf = std::min(halfWidth, std::min(halfHeight, halfDepth));
                const float invSqrt3 = 1.0f / std::sqrt(3.0f);
                const float dPlane = minHalf * invSqrt3;

                auto testPlane = [&](const Vec3& n)
                {
                    const float denom = dot(n, d);
                    if (denom <= 1.0e-7f)
                        return;

                    const float t = ((dPlane - ballRadius) - dot(n, p)) / denom;
                    if (t > 0.0f)
                        bestT = std::min(bestT, t);
                };

                if (containerShape == ContainerShape::tetrahedron)
                {
                    testPlane(Vec3(+1.0f, +1.0f, +1.0f) * invSqrt3);
                    testPlane(Vec3(-1.0f, -1.0f, +1.0f) * invSqrt3);
                    testPlane(Vec3(-1.0f, +1.0f, -1.0f) * invSqrt3);
                    testPlane(Vec3(+1.0f, -1.0f, -1.0f) * invSqrt3);
                }
                else
                {
                    testPlane(Vec3(+1.0f, +1.0f, +1.0f) * invSqrt3);
                    testPlane(Vec3(+1.0f, +1.0f, -1.0f) * invSqrt3);
                    testPlane(Vec3(+1.0f, -1.0f, +1.0f) * invSqrt3);
                    testPlane(Vec3(+1.0f, -1.0f, -1.0f) * invSqrt3);
                    testPlane(Vec3(-1.0f, +1.0f, +1.0f) * invSqrt3);
                    testPlane(Vec3(-1.0f, +1.0f, -1.0f) * invSqrt3);
                    testPlane(Vec3(-1.0f, -1.0f, +1.0f) * invSqrt3);
                    testPlane(Vec3(-1.0f, -1.0f, -1.0f) * invSqrt3);
                }
            }
            break;
        }

        if (bestT < std::numeric_limits<float>::max())
        {
            const float hitDistance = clampf(bestT, 0.0f, proxMax);
            flow.proximity = 1.0f - (hitDistance / proxMax);
        }
    }

    return flow;
}

std::array<BallState, PhysicsEngine::maxBalls> PhysicsEngine::getBallStates(float speedRef, int* outDriverIndex) const
{
    std::array<BallState, maxBalls> result {};

    int driverIndex = -1;
    float bestSpeed = -1.0f;

    const float safeSpeedRef = std::max(0.001f, speedRef);

    for (std::size_t i = 0; i < maxBalls; ++i)
    {
        if (!ballEnabled[i])
        {
            result[i].enabled = false;
            continue;
        }

        result[i].enabled = true;

        const auto pos = ballPos[i];
        result[i].posX = clampf(safeDiv(pos.x, halfWidth, 0.0f), -1.0f, 1.0f);
        result[i].posY = clampf(safeDiv(pos.y, halfHeight, 0.0f), -1.0f, 1.0f);
        result[i].posZ = clampf(safeDiv(pos.z, halfDepth, 0.0f), -1.0f, 1.0f);

        const float speed = length(ballVel[i]);
        result[i].speed = clampf(speed / safeSpeedRef, 0.0f, 1.0f);

        if (speed > bestSpeed)
        {
            bestSpeed = speed;
            driverIndex = static_cast<int>(i);
        }
    }

    if (outDriverIndex != nullptr)
        *outDriverIndex = driverIndex;

    return result;
}
