#include "Camera.hpp"
#include <glm/gtc/matrix_transform.hpp>

namespace gps {

    // =========================================================================
    // COURSE / LAB BOILERPLATE — constructor + lookAt view matrix
    // (same idea as Laboratory work on the Camera class)
    // =========================================================================
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        this->cameraPosition = cameraPosition; // Store the eye location in world space.
        this->cameraTarget = cameraTarget;     // Store the point the camera looks at.

        // Front = direction from eye to target, forced to unit length.
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        // Right = front × worldUp; unit length. Builds the local +X axis.
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        // Up = right × front; unit length. Completes the orthonormal camera basis.
        // (cameraUp param is unused; world up (0,1,0) is used via the cross products.)
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));
    }

    glm::mat4 Camera::getViewMatrix() {
        // Build the view matrix: world → camera space via lookAt(eye, center, up).
        // Center is "a point along the look direction" = position + front.
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    // =========================================================================
    // PROJECT CODE — movement on the horizontal plane (WASD)
    // Formula: newPos = oldPos ± speed * direction
    // =========================================================================
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        glm::vec3 front = cameraFrontDirection; // Copy the current look direction.
        front.y = 0.0f;                         // Flatten onto XZ so WASD does not fly up/down.
        if (glm::length(front) > 0.0f) {         // Avoid normalize(0) when looking straight up/down.
            front = glm::normalize(front);      // Restore unit length after zeroing Y.
        }

        // Horizontal right from flattened front × world up (strafe axis on the ground).
        glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));

        switch (direction) { // Choose which horizontal direction to walk.
            case MOVE_FORWARD:
                cameraPosition += front * speed; // Step along flattened front.
                break;
            case MOVE_BACKWARD:
                cameraPosition -= front * speed; // Step opposite to flattened front.
                break;
            case MOVE_RIGHT:
                cameraPosition += right * speed; // Strafe along horizontal right.
                break;
            case MOVE_LEFT:
                cameraPosition -= right * speed; // Strafe along horizontal left (-right).
                break;
        }
        // Keep target aligned with the (unchanged) full 3D look direction.
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    // =========================================================================
    // PROJECT CODE — Euler angles (course: geometric transforms / special
    // transforms). R = Ry(yaw) * Rx(pitch), then aim the default forward (-Z).
    // =========================================================================
    void Camera::rotate(float pitch, float yaw) {
        // Rotation around world Y (left/right look); degrees → radians for GLM.
        glm::mat4 yawMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(yaw), glm::vec3(0.0f, 1.0f, 0.0f));
        // Rotation around X (up/down look); degrees → radians for GLM.
        glm::mat4 pitchMatrix = glm::rotate(glm::mat4(1.0f), glm::radians(pitch), glm::vec3(1.0f, 0.0f, 0.0f));
        // Compose Euler orientation: yaw applied after pitch in this product order.
        glm::mat4 eulerMatrix = yawMatrix * pitchMatrix;

        // Rotate OpenGL's default forward (0,0,-1) into the new look direction.
        glm::vec3 front = glm::vec3(eulerMatrix * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f));
        cameraFrontDirection = glm::normalize(front); // Store as a unit look vector.

        // Rebuild right from new front × world up.
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        // Rebuild up from right × front so the basis stays orthonormal.
        cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));
        // Update the look-at point to match the new orientation.
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    // =========================================================================
    // PROJECT CODE — getters / setters for the scene logic
    // =========================================================================
    glm::vec3 Camera::getPosition() const {
        return cameraPosition; // Eye location (used by collision, spot light, etc.).
    }

    glm::vec3 Camera::getFrontDirection() const {
        return cameraFrontDirection; // Where the camera is facing (spot direction, etc.).
    }

    glm::vec3 Camera::getRightDirection() const {
        return cameraRightDirection; // Camera local +X axis.
    }

    glm::vec3 Camera::getUpDirection() const {
        return cameraUpDirection; // Camera local +Y axis.
    }

    void Camera::setPosition(glm::vec3 position) {
        cameraPosition = position; // Move the eye (e.g. after collision correction).
        // Keep looking the same way: target stays position + front.
        cameraTarget = cameraPosition + cameraFrontDirection;
    }
}
