#pragma once

#include <DirectXMath.h>

namespace scene {

// Turns around a target. Right-handed, y up, like glTF.
class OrbitCamera {
public:
    OrbitCamera(const DirectX::XMFLOAT3& target, float distance);

    // Angles in radians. The pitch is clamped before the camera reaches the vertical.
    void rotate(float yawChange, float pitchChange);
    // Multiplies the distance to the target, within limits.
    void zoom(float distanceFactor);

    [[nodiscard]] DirectX::XMFLOAT3 position() const;
    // For row vectors: clip = world * viewProjection. Depth goes from 0 (near) to 1 (far).
    [[nodiscard]] DirectX::XMMATRIX viewProjection(float aspectRatio) const;

private:
    DirectX::XMFLOAT3 target_;
    float distance_;
    float yaw_ = 0.0F;
    float pitch_ = 0.0F;
};

} // namespace scene
