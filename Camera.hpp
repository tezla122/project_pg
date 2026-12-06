#ifndef Camera_hpp
#define Camera_hpp

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

namespace gps {

    enum MOVE_DIRECTION {MOVE_FORWARD, MOVE_BACKWARD, MOVE_RIGHT, MOVE_LEFT};

    class Camera {

    public:
        // =====================================================================
        // COURSE / LAB BOILERPLATE — Camera interface from the lab template
        // =====================================================================
        Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp);
        glm::mat4 getViewMatrix();
        void move(MOVE_DIRECTION direction, float speed);
        // yaw  = rotation around Y (left/right look)
        // pitch = rotation around X (up/down look)
        void rotate(float pitch, float yaw);

        // =====================================================================
        // PROJECT CODE — helpers used by the scene (spot light, presentation,
        // collision, rain, etc.)
        // =====================================================================
        glm::vec3 getPosition() const;
        glm::vec3 getFrontDirection() const;
        glm::vec3 getRightDirection() const;
        glm::vec3 getUpDirection() const;
        void setPosition(glm::vec3 position);

    private:
        glm::vec3 cameraPosition;
        glm::vec3 cameraTarget;
        glm::vec3 cameraFrontDirection;
        glm::vec3 cameraRightDirection;
        glm::vec3 cameraUpDirection;
    };
}

#endif /* Camera_hpp */
