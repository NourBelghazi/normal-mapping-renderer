#include "scene/camera.h"

#include <algorithm>

using namespace DirectX;

namespace scene {
namespace {

constexpr float kVerticalFieldOfView = XMConvertToRadians(45.0F);
constexpr float kNearDistance = 0.1F;
constexpr float kFarDistance = 100.0F;
constexpr float kMinPitch = XMConvertToRadians(2.0F);
constexpr float kMaxPitch = XMConvertToRadians(85.0F);
constexpr float kMinDistance = 2.0F;
constexpr float kMaxDistance = 15.0F;

} // namespace

OrbitCamera::OrbitCamera(const XMFLOAT3& target, float distance)
    : target_(target), distance_(distance) {}

void OrbitCamera::rotate(float yawChange, float pitchChange) {
    yaw_ = XMScalarModAngle(yaw_ + yawChange);
    pitch_ = std::clamp(pitch_ + pitchChange, kMinPitch, kMaxPitch);
}

void OrbitCamera::zoom(float distanceFactor) {
    distance_ = std::clamp(distance_ * distanceFactor, kMinDistance, kMaxDistance);
}

XMFLOAT3 OrbitCamera::position() const {
    // With zero angles, the camera is on the +z side of the target. A positive pitch raises it.
    const XMVECTOR offset = XMVector3Transform(XMVectorSet(0.0F, 0.0F, distance_, 0.0F),
                                               XMMatrixRotationRollPitchYaw(-pitch_, yaw_, 0.0F));
    XMFLOAT3 position = {};
    XMStoreFloat3(&position, XMLoadFloat3(&target_) + offset);
    return position;
}

XMMATRIX OrbitCamera::viewProjection(float aspectRatio) const {
    const XMFLOAT3 eye = position();
    const XMMATRIX view = XMMatrixLookAtRH(XMLoadFloat3(&eye), XMLoadFloat3(&target_),
                                           XMVectorSet(0.0F, 1.0F, 0.0F, 0.0F));
    return view *
           XMMatrixPerspectiveFovRH(kVerticalFieldOfView, aspectRatio, kNearDistance, kFarDistance);
}

} // namespace scene
