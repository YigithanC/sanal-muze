#include "Camera.h"
#include <algorithm>

Camera::Camera(glm::vec3 position)
    : Position(position), WorldUp(0.0f, 1.0f, 0.0f), Front(0.0f, 0.0f, -1.0f) {
    updateVectors();
}

glm::mat4 Camera::GetViewMatrix() const {
    return glm::lookAt(Position, Position + Front, Up);
}

void Camera::ProcessKeyboard(CameraMovement dir, float dt) {
    const float v = Speed * dt;
    // Yatay hareket: Y ekseni sabit (uçuş yok)
    glm::vec3 flatFront = glm::normalize(glm::vec3(Front.x, 0.0f, Front.z));
    glm::vec3 flatRight = glm::normalize(glm::vec3(Right.x, 0.0f, Right.z));

    if (dir == FORWARD)  Position += flatFront * v;
    if (dir == BACKWARD) Position -= flatFront * v;
    if (dir == LEFT)     Position -= flatRight * v;
    if (dir == RIGHT)    Position += flatRight * v;

    // Göz yüksekliği sabit
    Position.y = 1.7f;
}

void Camera::ProcessMouseMovement(float xoffset, float yoffset) {
    Yaw   += xoffset * Sensitivity;
    Pitch += yoffset * Sensitivity;
    Pitch  = std::clamp(Pitch, -89.0f, 89.0f);
    updateVectors();
}

void Camera::ProcessMouseScroll(float yoffset) {
    Fov = std::clamp(Fov - yoffset, 20.0f, 90.0f);
}

void Camera::updateVectors() {
    glm::vec3 front;
    front.x = cosf(glm::radians(Yaw)) * cosf(glm::radians(Pitch));
    front.y = sinf(glm::radians(Pitch));
    front.z = sinf(glm::radians(Yaw)) * cosf(glm::radians(Pitch));
    Front = glm::normalize(front);
    Right = glm::normalize(glm::cross(Front, WorldUp));
    Up    = glm::normalize(glm::cross(Right, Front));
}
