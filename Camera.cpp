#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>

namespace gps {

    // =========================================================================
    // COURSE / LAB BOILERPLATE — constructor + lookAt view matrix
    // (same idea as Laboratory work on the Camera class)
    // =========================================================================
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;

        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        // right-handed basis: right = front × worldUp
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));
    }

    glm::mat4 Camera::getViewMatrix() {
        // View matrix from course: lookAt(eye, center, up)
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    // =========================================================================
    // PROJECT CODE — movement on the horizontal plane (WASD)
    // Formula: newPos = oldPos ± speed * direction
    // =========================================================================
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        glm::vec3 front = cameraFrontDirection;
        front.y = 0.0f;
        if (glm::length(front) > 0.0f) {
            front = glm::normalize(front);
        }

        glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));

        switch (direction) {
            case MOVE_FORWARD:
                cameraPosition += front * speed;
                break;
            case MOVE_BACKWARD:
                cameraPosition -= front * speed;
                break;
            case MOVE_RIGHT:
                cameraPosition += right * speed;
                break;
            case MOVE_LEFT:
                cameraPosition -= right * speed;
                break;
        }
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    // =========================================================================
    // PROJECT CODE — Euler angles (course: geometric transforms / special
    // transforms). R = Ry(yaw) * Rx(pitch), then aim the default forward (-Z).
    // =========================================================================
    void Camera::rotate(float pitch, float yaw) {
        glm::mat4 yawMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(yaw), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4 pitchMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(pitch), glm::vec3(1.0f, 0.0f, 0.0f));
        glm::mat4 eulerMatrix = yawMatrix * pitchMatrix;

        glm::vec3 front = glm::vec3(eulerMatrix * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f));
        cameraFrontDirection = glm::normalize(front);

        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    // =========================================================================
    // PROJECT CODE — getters / setters for the scene logic
    // =========================================================================
    glm::vec3 Camera::getPosition() const {
        return cameraPosition;
    }

    glm::vec3 Camera::getFrontDirection() const {
        return cameraFrontDirection;
    }

    glm::vec3 Camera::getRightDirection() const {
        return cameraRightDirection;
    }

    glm::vec3 Camera::getUpDirection() const {
        return cameraUpDirection;
    }

    void Camera::setPosition(glm::vec3 position) {
        cameraPosition = position;
        cameraTarget = cameraPosition + cameraFrontDirection;
    }
}
