#include <algorithm>
#include <cmath>

#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

#include "GLIM/Graphics/Camera.hpp"

static constexpr inline glm::vec2 ToGlm(gl::Vector2f v) noexcept {
    return glm::vec2(v.x, v.y);
}

static constexpr inline glm::vec3 ToGlm(gl::Vector3f v) noexcept {
    return glm::vec3(v.x, v.y, v.z);
}

using namespace gl;

static Angle RemoveFullTurns(Angle angle) noexcept {
    return Radians(std::fmod(angle.AsRadians(), Degrees(360.f).AsRadians()));
}

#pragma region Camera 2D

void Camera2D::updateVpMatrix() {
    const glm::mat4 projMat = glm::ortho(0.f, m_Size.x, m_Size.y, 0.f);

    const Vector2f halfSize = m_Size / 2.f;

    glm::mat4 viewMat = glm::translate(glm::mat4(1.f), glm::vec3(ToGlm(halfSize), 0.f));
    viewMat = glm::scale(viewMat, glm::vec3(m_Zoom, m_Zoom, 1.f));
    viewMat = glm::rotate(viewMat, -m_Rotation.AsRadians(), glm::vec3(0.f, 0.f, 1.f));
    viewMat = glm::translate(viewMat, glm::vec3(ToGlm(-(m_Position + halfSize)), 0.f));

    m_VPMat = projMat * viewMat;
}

Camera2D::Camera2D() {
    updateVpMatrix();
}

Camera2D::Camera2D(Vector2f position, Vector2f size) {
    m_Position = position;
    m_Size = size;

    updateVpMatrix();
}

void Camera2D::Move(Vector2f delta) {
    m_Position += delta;

    updateVpMatrix();
}

void Camera2D::Rotate(Angle delta) {
    m_Rotation = RemoveFullTurns(m_Rotation + delta);

    updateVpMatrix();
}

void Camera2D::Zoom(float delta) {
    m_Zoom = glm::clamp(m_Zoom + delta, MinZoom, MaxZoom);

    updateVpMatrix();
}

void Camera2D::SetPosition(Vector2f position) {
    m_Position = position;

    updateVpMatrix();
}

void Camera2D::SetCenter(Vector2f center) {
    m_Position = center - m_Size / 2.f;

    updateVpMatrix();
}

void Camera2D::SetSize(Vector2f size) {
    m_Size = size;

    updateVpMatrix();
}

void Camera2D::SetRotation(Angle rotation) {
    m_Rotation = RemoveFullTurns(rotation);

    updateVpMatrix();
}

void Camera2D::SetZoom(float zoom) {
    m_Zoom = glm::clamp(zoom, MinZoom, MaxZoom);

    updateVpMatrix();
}

#pragma region Camera 3D

void Camera3D::clampRotation() {
    m_Yaw = RemoveFullTurns(m_Yaw);
    m_Pitch = std::clamp(m_Pitch, -MaxPitch, MaxPitch);
}

void Camera3D::updateForward() {
    const float cos_y = std::cos(m_Yaw.AsRadians());
    const float sin_y = std::sin(m_Yaw.AsRadians());

    const float cos_p = std::cos(m_Pitch.AsRadians());
    const float sin_p = std::sin(m_Pitch.AsRadians());

    m_Forward = Vector3f(
        cos_y * cos_p, sin_p, sin_y * cos_p
    ).Normalize();
}

void Camera3D::updateVpMatrix() {
    const glm::mat4 projectionMat = glm::perspective(m_FOV.AsRadians(), m_Aspect, m_Near, m_Far);

    const glm::vec3 pos = ToGlm(m_Position);
    const glm::mat4 viewMat = glm::lookAt(pos, pos + ToGlm(m_Forward), ToGlm(Up));

    m_VPMat = projectionMat * viewMat;
}

Camera3D::Camera3D() {
    clampRotation();
    updateForward();
    updateVpMatrix();
}

Camera3D::Camera3D(Vector3f position, Angle yaw, Angle pitch) {
    m_Position = position;
    m_Yaw = yaw;
    m_Pitch = pitch;

    clampRotation();
    updateForward();
    updateVpMatrix();
}

void Camera3D::Move(Vector3f delta) {
    m_Position += delta;

    updateVpMatrix();
}

void Camera3D::Rotate(Angle yaw, Angle pitch) {
    m_Yaw += yaw;
    m_Pitch += pitch;

    clampRotation();
    updateForward();
    updateVpMatrix();
}

void Camera3D::SetPosition(Vector3f position) {
    m_Position = position;

    updateVpMatrix();
}

void Camera3D::SetRotation(Angle yaw, Angle pitch) {
    m_Yaw = yaw;
    m_Pitch = pitch;

    clampRotation();
    updateForward();
    updateVpMatrix();
}

void Camera3D::LookAt(Vector3f target) {
    const Vector3f direction = target - m_Position;
    if (direction.LengthSquared() <= 0.f) return;

    const Vector3f d = direction.Normalize();

    m_Yaw = Radians(std::atan2(d.z, d.x));
    m_Pitch = Radians(std::asin(glm::clamp(d.y, -1.f, 1.f)));

    clampRotation();
    updateForward();
    updateVpMatrix();
}

void Camera3D::SetFov(Angle fov) {
    m_FOV = fov;

    updateVpMatrix();
}

void Camera3D::SetAspect(float aspect) {
    m_Aspect = aspect;

    updateVpMatrix();
}

void Camera3D::SetClipping(float near, float far) {
    m_Near = near;
    m_Far = far;

    updateVpMatrix();
}

Vector3f Camera3D::GetRight() const {
    return m_Forward.Cross(Up).Normalize();
}

Vector3f Camera3D::GetFront() const {
    return Vector3f(m_Forward.x, 0.f, m_Forward.z).Normalize();
}

Vector3f Camera3D::GetUp() const {
    return GetRight().Cross(m_Forward).Normalize();
}
