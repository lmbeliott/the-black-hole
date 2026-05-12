//
// Created by Victor  on 10/05/2026.
//
module;

#include <cstdint>
#include <glm/glm.hpp>


export module engine;

export struct Time {
    uint64_t time;
    double deltaTime = 0.0;
    uint64_t frequency;
};

export struct Deplacements {
    float moveX = 0;
    float moveY = 0;
    float moveZ = 0;
    float deltaYaw = 0;
    float deltaPitch = 0;
};

export struct Camera {
    glm::vec3 position;
    glm::vec3 forward;
    glm::vec3 up;
    glm::vec3 right;
    glm::vec2 fovs;
};

export struct Engine {
    Camera camera;
    Deplacements userDeplacements;
    Time time;
    float SchwarzschildRadius;
};




glm::vec3 rotateRodrigues(const glm::vec3& v, const glm::vec3& axis, float angle)
{
    float cosA = glm::cos(angle);
    float sinA = glm::sin(angle);
    return v * cosA
         + glm::cross(axis, v) * sinA
         + axis * glm::dot(axis, v) * (1.0f - cosA);
}

glm::vec3 normalizeOr(const glm::vec3& v, const glm::vec3& fallback)
{
    const float lengthSquared = glm::dot(v, v);
    if (lengthSquared <= 1e-8f) {
        return fallback;
    }
    return v * glm::inversesqrt(lengthSquared);
}

glm::vec3 cameraRight(const glm::vec3& forward, const glm::vec3& previousRight)
{
    constexpr glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    glm::vec3 candidate = glm::cross(worldUp, forward);

    if (glm::dot(candidate, candidate) <= 1e-8f) {
        candidate = previousRight - forward * glm::dot(previousRight, forward);
    }

    if (glm::dot(candidate, candidate) <= 1e-8f) {
        candidate = glm::cross(glm::vec3(0.0f, 0.0f, 1.0f), forward);
    }

    return normalizeOr(candidate, glm::vec3(1.0f, 0.0f, 0.0f));
}

void orthonormalizeCamera(glm::vec3& forward, glm::vec3& up, glm::vec3& right)
{
    forward = normalizeOr(forward, glm::vec3(0.0f, 0.0f, 1.0f));
    right = cameraRight(forward, right);
    up = normalizeOr(glm::cross(forward, right), glm::vec3(0.0f, 1.0f, 0.0f));
}

export void UpdateCamera(
    glm::vec3& position,
    glm::vec3& forward,
    glm::vec3& up,
    glm::vec3& right,
    const float deltaTime,
    const float moveX, const float moveY, const float moveZ,
    const float deltaYaw, const float deltaPitch,
    const float maxPitch = glm::radians(89.0f))
{
    constexpr glm::vec3 worldUp(0.0f, 1.0f, 0.0f);

    orthonormalizeCamera(forward, up, right);

    forward = rotateRodrigues(forward, worldUp, deltaYaw);
    right = cameraRight(forward, right);
    forward = rotateRodrigues(forward, right, deltaPitch);
    orthonormalizeCamera(forward, up, right);

    float sinPitch = forward.y;
    float maxSin   = glm::sin(maxPitch);

    if (sinPitch > maxSin) {
        float currentPitch = glm::asin(sinPitch);
        float correction = maxPitch - currentPitch;
        forward = rotateRodrigues(forward, right, correction);
    } else if (sinPitch < -maxSin) {
        float currentPitch = glm::asin(sinPitch);
        float correction = -maxPitch - currentPitch;
        forward = rotateRodrigues(forward, right, correction);
    }

    orthonormalizeCamera(forward, up, right);

    glm::vec3 displacement = moveX * right + moveY * up + moveZ * forward;
    const float displacementLengthSquared = glm::dot(displacement, displacement);
    if (displacementLengthSquared > 1.0f) {
        displacement *= glm::inversesqrt(displacementLengthSquared);
    }
    position += displacement * static_cast<float>(deltaTime);
}
