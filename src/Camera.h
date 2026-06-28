#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum CameraMovement { FORWARD, BACKWARD, LEFT, RIGHT };

class Camera {
public:
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    float Yaw         = -90.0f;
    float Pitch       =   0.0f;
    float Speed       =   4.0f;
    float Sensitivity =   0.08f;
    float Fov         =  60.0f;

    explicit Camera(glm::vec3 position = glm::vec3(0.0f, 1.7f, 8.0f));

    glm::mat4 GetViewMatrix() const;
    void ProcessKeyboard(CameraMovement dir, float dt);
    void ProcessMouseMovement(float xoffset, float yoffset);
    void ProcessMouseScroll(float yoffset);

private:
    void updateVectors();
};
