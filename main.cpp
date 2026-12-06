// =============================================================================
// project_pg — Photorealistic cottage in the deep woods (OpenGL / GLFW / GLM)
// Built on the CGIS lab template. Sections marked:
//   COURSE / LAB BOILERPLATE  — window, callbacks skeleton, FBO, draw helpers
//   PROJECT CODE              — scene logic written for this project
// =============================================================================

#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"

#include <iostream>
#include <cmath>
#include <algorithm>
#include <vector>

// =============================================================================
// COURSE / LAB BOILERPLATE — window + shared GL state
// =============================================================================
gps::Window myWindow;

glm::mat4 model;
glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;
glm::mat4 lightRotation;

GLint modelLoc;
GLint viewLoc;
GLint projectionLoc;
GLint normalMatrixLoc;
GLint lightDirLoc;
GLint lightColorLoc;

const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
GLuint shadowMapFBO;
GLuint depthMapTexture;
bool showDepthMap = false;

// =============================================================================
// PROJECT CODE — camera (Euler yaw/pitch) + input
// =============================================================================
gps::Camera myCamera(
    glm::vec3(0.0f, 2.4f, 10.0f),
    glm::vec3(0.0f, 1.2f, 0.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

float cameraSpeed = 0.1f;
bool pressedKeys[1024];

float yaw = 0.0f;      // look toward -Z (cottage)
float pitch = -8.0f;
float lastX = 512.0f;
float lastY = 384.0f;
bool firstMouse = true;
float mouseSensitivity = 0.1f;

// teapot transform (scale / translate / rotate from keyboard)
float teapotAngle = 0.0f;
float teapotScale = 0.85f;
glm::vec3 teapotPos = glm::vec3(1.6f, 0.0f, 3.2f);

// sun (directional light) angle around Y — drives shadows
float lightAngle = 40.0f;
glm::vec3 lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
glm::vec3 lightColor = glm::vec3(1.0f, 0.96f, 0.88f);

// point light — warm porch lamp near the cottage door
glm::vec3 pointLightPos = glm::vec3(0.0f, 2.4f, 2.2f);
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.55f, 0.22f);

// spot light follows the camera (flashlight)
glm::vec3 spotLightColor = glm::vec3(0.7f, 0.85f, 1.0f);
bool spotEnabled = true;

// render modes: 0 solid, 1 wireframe, 2 polygonal (flat), 3 smooth
int renderMode = 0;

bool fogEnabled = true;
float animTime = 0.0f; // tree sway / presentation motion

// clearing bounds + cottage collision AABB
const float PLATFORM_HALF = 14.0f;
bool collisionEnabled = true;
glm::vec3 cottageCenter = glm::vec3(0.0f, 1.5f, -1.5f);
glm::vec3 cottageHalf = glm::vec3(3.2f, 2.0f, 3.0f);

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// models
gps::Model3D teapot;
gps::Model3D ground;
gps::Model3D lightCube;
gps::Model3D screenQuad;
gps::Model3D cottage;
gps::Model3D pineTall;
gps::Model3D pineMedium;
gps::Model3D pineSmall;
gps::Model3D birch;
gps::Model3D roundTree;
gps::Model3D bush;
gps::Model3D stump;
gps::Model3D logModel;
gps::Model3D mossyRock;
gps::Model3D rockLarge;
gps::Model3D mushrooms;
gps::Model3D deadTree;

// shaders
gps::Shader myBasicShader;
gps::Shader depthMapShader;
gps::Shader lightShader;
gps::Shader screenQuadShader;

struct TreeInstance {
    gps::Model3D* model;
    glm::vec3 position;
    float yawDeg;
    float scale;
    float swayPhase;
};

std::vector<TreeInstance> treeInstances;

// =============================================================================
// COURSE / LAB BOILERPLATE — GL error helper
// =============================================================================
GLenum glCheckError_(const char *file, int line)
{
    GLenum errorCode; // Holds the next OpenGL error code from the queue
    while ((errorCode = glGetError()) != GL_NO_ERROR) { // Drain all pending GL errors until the queue is empty
        std::string error; // Human-readable name for the current error code
        switch (errorCode) { // Map the numeric GL error to a string label
            case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break; // Enum argument was invalid
            case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break; // Numeric argument out of range
            case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break; // Operation illegal in current state
            case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break; // GL could not allocate memory
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break; // Incomplete / wrong FBO use
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl; // Print error name with source file and line
    }
    return errorCode; // Return last error (GL_NO_ERROR if the queue was empty / cleared)
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// =============================================================================
// PROJECT CODE — keep camera above ground and outside the cottage
// =============================================================================
void resolveCameraCollision()
{
    if (!collisionEnabled) { // Collision toggle off (key C)
        return; // Do not modify the camera position
    }

    glm::vec3 pos = myCamera.getPosition(); // Current eye position in world space

    if (pos.y < 0.5f) { // Camera sank below the minimum height
        pos.y = 0.5f; // Clamp so the eye stays above the ground
    }

    pos.x = std::max(-PLATFORM_HALF, std::min(PLATFORM_HALF, pos.x)); // Clamp X inside the clearing bounds
    pos.z = std::max(-PLATFORM_HALF, std::min(PLATFORM_HALF, pos.z)); // Clamp Z inside the clearing bounds

    glm::vec3 minB = cottageCenter - cottageHalf; // Cottage AABB minimum corner
    glm::vec3 maxB = cottageCenter + cottageHalf; // Cottage AABB maximum corner
    const float radius = 0.4f; // Soft radius treated as the camera's collision size

    if (pos.x > minB.x - radius && pos.x < maxB.x + radius && // Overlap test on X (AABB expanded by radius)
        pos.y > minB.y - radius && pos.y < maxB.y + radius && // Overlap test on Y
        pos.z > minB.z - radius && pos.z < maxB.z + radius) { // Overlap test on Z — inside cottage volume

        float dx = std::min(std::abs(pos.x - (minB.x - radius)), std::abs((maxB.x + radius) - pos.x)); // Penetration depth toward nearer X face
        float dz = std::min(std::abs(pos.z - (minB.z - radius)), std::abs((maxB.z + radius) - pos.z)); // Penetration depth toward nearer Z face

        if (dx < dz) { // Smaller fix is along X — push out left/right
            pos.x = (pos.x < cottageCenter.x) ? (minB.x - radius) : (maxB.x + radius); // Snap to the nearer vertical side
        } else { // Smaller fix is along Z — push out front/back
            pos.z = (pos.z < cottageCenter.z) ? (minB.z - radius) : (maxB.z + radius); // Snap to the nearer depth side
        }
    }

    myCamera.setPosition(pos); // Apply the corrected position (look direction unchanged)
}

void applyRenderMode()
{
    if (renderMode == 1) { // Wireframe mode (key 2)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // Draw triangle edges only
    } else { // Solid / flat / smooth modes
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Fill triangle faces
    }

    myBasicShader.useShaderProgram(); // Bind the main shading program before setting uniforms
    int flat = (renderMode == 2) ? 1 : 0; // 1 only for polygonal/flat mode (key 3)
    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "flatShading"), flat); // Tell basic.frag which normal mode to use
}

void printControls()
{
    std::cout << "\n=== project_pg — Cottage in the Woods ===\n" // Banner header for the controls help
              << "WASD          move camera\n" // Document camera walk keys
              << "Mouse         look (Euler yaw/pitch)\n" // Document mouse look
              << "Space/Ctrl    up / down\n" // Document vertical fly keys
              << "Q/E           rotate teapot\n" // Document teapot yaw
              << "R/F           scale teapot\n" // Document teapot scale
              << "Arrows        translate teapot\n" // Document teapot translation
              << "J/L           rotate sun (shadows)\n" // Document sun orbit keys
              << "1/2/3/4       solid / wireframe / polygonal / smooth\n" // Document render modes
              << "B             toggle fog\n" // Document fog toggle
              << "V             toggle flashlight (spot)\n" // Document spot toggle
              << "C             toggle collision\n" // Document collision toggle
              << "M             show shadow depth map\n" // Document depth-map debug
              << "Esc           quit\n" // Document quit key
              << "=========================================\n\n"; // Closing banner
}

// =============================================================================
// COURSE / LAB BOILERPLATE — window / input callbacks
// =============================================================================
void windowResizeCallback(GLFWwindow* window, int width, int height)
{
    fprintf(stdout, "Window resized! New width: %d , and height: %d\n", width, height); // Log the new window size
    if (height == 0) { // Avoid divide-by-zero in the aspect ratio
        height = 1; // Force a minimum height of 1 pixel
    }
    myWindow.setWindowDimensions({ width, height }); // Store width/height in the Window wrapper
    glViewport(0, 0, width, height); // Match the GL viewport to the new framebuffer size

    myBasicShader.useShaderProgram(); // Activate the main shader to update its projection
    projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 200.0f); // Rebuild perspective with new aspect
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection)); // Upload projection to basic shader
    lightShader.useShaderProgram(); // Activate the light-marker shader
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), // Find light shader projection uniform
                       1, GL_FALSE, glm::value_ptr(projection)); // Upload the same projection matrix
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) { // Esc pressed this frame
        glfwSetWindowShouldClose(window, GL_TRUE); // Signal the main loop to exit
    }

    if (action == GLFW_PRESS) { // One-shot toggles / mode changes on key down
        if (key == GLFW_KEY_1) { renderMode = 0; } // Solid fill + smooth shading
        if (key == GLFW_KEY_2) { renderMode = 1; } // Wireframe
        if (key == GLFW_KEY_3) { renderMode = 2; } // Polygonal / flat shading
        if (key == GLFW_KEY_4) { renderMode = 3; } // Smooth shading (fill)
        if (key == GLFW_KEY_B) { fogEnabled = !fogEnabled; } // Toggle distance fog
        if (key == GLFW_KEY_V) { spotEnabled = !spotEnabled; } // Toggle camera flashlight
        if (key == GLFW_KEY_C) { collisionEnabled = !collisionEnabled; } // Toggle AABB collision
        if (key == GLFW_KEY_M) { showDepthMap = !showDepthMap; } // Toggle shadow-map debug view
    }

    if (key >= 0 && key < 1024) { // Valid index into pressedKeys[]
        if (action == GLFW_PRESS) { // Key went down
            pressedKeys[key] = true; // Mark held for continuous movement polling
        } else if (action == GLFW_RELEASE) { // Key went up
            pressedKeys[key] = false; // Clear held state
        }
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse) { // First mouse event after cursor capture
        lastX = static_cast<float>(xpos); // Seed last X so the first delta is zero
        lastY = static_cast<float>(ypos); // Seed last Y so the first delta is zero
        firstMouse = false; // Do not seed again on later events
    }

    float xoffset = static_cast<float>(xpos) - lastX; // Horizontal mouse delta this event
    float yoffset = lastY - static_cast<float>(ypos); // Vertical delta (inverted: up mouse → look up)
    lastX = static_cast<float>(xpos); // Remember current X for the next event
    lastY = static_cast<float>(ypos); // Remember current Y for the next event

    yaw -= xoffset * mouseSensitivity; // Apply horizontal look to yaw (left/right)
    pitch += yoffset * mouseSensitivity; // Apply vertical look to pitch (up/down)

    if (pitch > 89.0f)  pitch = 89.0f; // Clamp pitch so the camera cannot flip over
    if (pitch < -89.0f) pitch = -89.0f; // Clamp pitch so the camera cannot flip under

    myCamera.rotate(pitch, yaw); // Rebuild camera front/right/up from Euler angles
}

void processMovement()
{
    if (pressedKeys[GLFW_KEY_W]) { // W held — walk forward
        myCamera.move(gps::MOVE_FORWARD, cameraSpeed); // Translate along horizontal front
    }
    if (pressedKeys[GLFW_KEY_S]) { // S held — walk backward
        myCamera.move(gps::MOVE_BACKWARD, cameraSpeed); // Translate opposite to front
    }
    if (pressedKeys[GLFW_KEY_A]) { // A held — strafe left
        myCamera.move(gps::MOVE_LEFT, cameraSpeed); // Translate along -right
    }
    if (pressedKeys[GLFW_KEY_D]) { // D held — strafe right
        myCamera.move(gps::MOVE_RIGHT, cameraSpeed); // Translate along +right
    }
    if (pressedKeys[GLFW_KEY_SPACE]) { // Space held — fly up
        myCamera.setPosition(myCamera.getPosition() + glm::vec3(0.0f, cameraSpeed, 0.0f)); // Add cameraSpeed on world Y
    }
    if (pressedKeys[GLFW_KEY_LEFT_CONTROL]) { // Ctrl held — fly down
        myCamera.setPosition(myCamera.getPosition() - glm::vec3(0.0f, cameraSpeed, 0.0f)); // Subtract cameraSpeed on world Y
    }

    // teapot rotation / scale / translation
    if (pressedKeys[GLFW_KEY_Q]) { // Q held — rotate teapot left
        teapotAngle -= 1.0f; // Decrease yaw degrees
    }
    if (pressedKeys[GLFW_KEY_E]) { // E held — rotate teapot right
        teapotAngle += 1.0f; // Increase yaw degrees
    }
    if (pressedKeys[GLFW_KEY_R]) { // R held — enlarge teapot
        teapotScale += 0.01f; // Increase uniform scale
    }
    if (pressedKeys[GLFW_KEY_F]) { // F held — shrink teapot
        teapotScale = std::max(0.2f, teapotScale - 0.01f); // Decrease scale but never below 0.2
    }
    if (pressedKeys[GLFW_KEY_LEFT]) { // Left arrow — move teapot on -X
        teapotPos.x -= 0.05f; // Shift world X left
    }
    if (pressedKeys[GLFW_KEY_RIGHT]) { // Right arrow — move teapot on +X
        teapotPos.x += 0.05f; // Shift world X right
    }
    if (pressedKeys[GLFW_KEY_UP]) { // Up arrow — move teapot on -Z
        teapotPos.z -= 0.05f; // Shift world Z toward -Z
    }
    if (pressedKeys[GLFW_KEY_DOWN]) { // Down arrow — move teapot on +Z
        teapotPos.z += 0.05f; // Shift world Z toward +Z
    }

    if (pressedKeys[GLFW_KEY_J]) { // J held — rotate sun clockwise (decrease angle)
        lightAngle -= 1.0f; // Orbit directional light around Y
    }
    if (pressedKeys[GLFW_KEY_L]) { // L held — rotate sun counter-clockwise
        lightAngle += 1.0f; // Orbit directional light around Y
    }

    resolveCameraCollision(); // After movement, keep the camera valid vs ground/cottage
}

// =============================================================================
// COURSE / LAB BOILERPLATE — init window / GL state / models / shaders / FBO
// =============================================================================
void initOpenGLWindow()
{
    myWindow.Create(1024, 768, "PG Project — Cottage in the Woods"); // Create GLFW window and GL context
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED); // Hide/lock cursor for FPS mouse look
}

void setWindowCallbacks()
{
    glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback); // Register resize handler
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback); // Register keyboard handler
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback); // Register mouse-move handler
}

void initOpenGLState()
{
    glClearColor(0.45f, 0.55f, 0.52f, 1.0f); // Fog-matching clear color (green-grey)
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height); // Full-window viewport
    glEnable(GL_FRAMEBUFFER_SRGB); // Enable sRGB framebuffer conversion for nicer colors
    glEnable(GL_DEPTH_TEST); // Enable depth buffering so nearer fragments win
    glDepthFunc(GL_LESS); // Pass fragments with smaller depth values
    glEnable(GL_CULL_FACE); // Skip drawing back faces for performance
    glCullFace(GL_BACK); // Cull faces oriented away from the camera
    glFrontFace(GL_CCW); // Counter-clockwise winding defines front faces
}

void initModels()
{
    teapot.LoadModel("objects/teapot/teapot20segUT.obj", "objects/teapot/"); // Load interactive teapot mesh + textures
    ground.LoadModel("objects/ground/ground.obj", "objects/ground/"); // Load ground plane mesh + textures
    lightCube.LoadModel("objects/cube/cube.obj", "objects/cube/"); // Load cube used as light markers
    screenQuad.LoadModel("objects/quad/quad.obj", "objects/quad/"); // Load fullscreen quad for depth-map debug

    cottage.LoadModel("objects/cottage/cottage-house.obj", "objects/cottage/"); // Load cottage mesh + textures
    pineTall.LoadModel("objects/forest/pine_tall.obj", "objects/forest/"); // Load tall pine mesh
    pineMedium.LoadModel("objects/forest/pine_medium.obj", "objects/forest/"); // Load medium pine mesh
    pineSmall.LoadModel("objects/forest/pine_small.obj", "objects/forest/"); // Load small pine mesh
    birch.LoadModel("objects/forest/birch.obj", "objects/forest/"); // Load birch mesh
    roundTree.LoadModel("objects/forest/round_large.obj", "objects/forest/"); // Load round canopy tree mesh
    bush.LoadModel("objects/forest/bush.obj", "objects/forest/"); // Load bush mesh
    stump.LoadModel("objects/forest/stump.obj", "objects/forest/"); // Load stump mesh
    logModel.LoadModel("objects/forest/log.obj", "objects/forest/"); // Load fallen log mesh
    mossyRock.LoadModel("objects/forest/rock_mossy.obj", "objects/forest/"); // Load mossy rock mesh
    rockLarge.LoadModel("objects/forest/rock_large.obj", "objects/forest/"); // Load large rock mesh
    mushrooms.LoadModel("objects/forest/mushrooms.obj", "objects/forest/"); // Load mushrooms mesh
    deadTree.LoadModel("objects/forest/dead_tree.obj", "objects/forest/"); // Load dead tree mesh

    // ring of trees around the cottage clearing
    treeInstances = { // Place many tree instances around the clearing
        { &pineTall,   glm::vec3(-8.0f, 0.0f, -6.0f),  15.0f, 1.15f, 0.2f }, // Tall pine instance
        { &pineTall,   glm::vec3( 8.5f, 0.0f, -5.5f), -20.0f, 1.25f, 1.1f }, // Tall pine instance
        { &pineTall,   glm::vec3(-10.0f,0.0f,  2.0f),  40.0f, 1.05f, 2.0f }, // Tall pine instance
        { &pineMedium, glm::vec3( 9.5f, 0.0f,  3.5f), -55.0f, 1.20f, 0.7f }, // Medium pine instance
        { &pineMedium, glm::vec3(-6.5f, 0.0f,  8.0f),  80.0f, 1.10f, 1.6f }, // Medium pine instance
        { &pineSmall,  glm::vec3( 5.5f, 0.0f,  8.5f), -10.0f, 1.00f, 0.4f }, // Small pine instance
        { &birch,      glm::vec3(-4.0f, 0.0f, -9.0f),  25.0f, 1.00f, 1.3f }, // Birch instance
        { &birch,      glm::vec3( 3.5f, 0.0f, -10.0f),-35.0f, 0.95f, 2.2f }, // Birch instance
        { &roundTree,  glm::vec3(-11.0f,0.0f, -2.5f),  60.0f, 1.10f, 0.9f }, // Round tree instance
        { &roundTree,  glm::vec3( 11.0f,0.0f, -1.0f), -70.0f, 1.05f, 1.8f }, // Round tree instance
        { &deadTree,   glm::vec3(-2.5f, 0.0f,  9.5f), 120.0f, 1.00f, 0.0f }, // Dead tree instance
        { &pineTall,   glm::vec3( 0.0f, 0.0f,-12.0f),   5.0f, 1.35f, 1.4f }, // Tall pine at back
        { &pineMedium, glm::vec3(-12.0f,0.0f,  6.5f),  95.0f, 1.15f, 0.5f }, // Medium pine instance
        { &pineSmall,  glm::vec3( 12.0f,0.0f,  7.0f), -90.0f, 1.05f, 2.5f }, // Small pine instance
    };

    myCamera.rotate(pitch, yaw); // Apply initial pitch/yaw so start orientation matches globals
}

void initShaders()
{
    myBasicShader.loadShader("shaders/basic.vert", "shaders/basic.frag"); // Compile/link main Phong + shadow shader
    depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag"); // Compile/link shadow-pass depth shader
    lightShader.loadShader("shaders/lightCube.vert", "shaders/lightCube.frag"); // Compile/link light-marker shader
    screenQuadShader.loadShader("shaders/screenQuad.vert", "shaders/screenQuad.frag"); // Compile/link depth-map debug shader
}

void initUniforms()
{
    myBasicShader.useShaderProgram(); // Bind basic shader before uploading initial uniforms

    model = glm::mat4(1.0f); // Start with an identity model matrix
    modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model"); // Cache location of "model"
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model)); // Upload initial model matrix

    view = myCamera.getViewMatrix(); // Build view matrix from the current camera
    viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view"); // Cache location of "view"
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view)); // Upload initial view matrix

    normalMatrix = glm::mat3(glm::inverseTranspose(view * model)); // Correct normals for non-uniform transforms
    normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix"); // Cache location of "normalMatrix"

    projection = glm::perspective( // Build a perspective projection matrix
        glm::radians(45.0f), // Vertical FOV of 45 degrees
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height, // Aspect ratio
        0.1f, 200.0f); // Near and far clip planes
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection"); // Cache location of "projection"
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection)); // Upload projection matrix

    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir"); // Cache directional light direction location
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor"); // Cache directional light color location
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor)); // Upload sun color (direction is updated each frame)

    // porch lamp (point light)
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(pointLightPos)); // Upload point-light world position
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(pointLightColor)); // Upload point-light RGB
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointConstant"), 1.0f); // Upload attenuation Kc
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointLinear"), 0.09f); // Upload attenuation Kl
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointQuadratic"), 0.032f); // Upload attenuation Kq

    // spot light (flashlight constants) 
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor"), 1, glm::value_ptr(spotLightColor)); // Upload spot RGB
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotCutoff"), std::cos(glm::radians(12.5f))); // Inner cone cosine
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotOuterCutoff"), std::cos(glm::radians(17.5f))); // Outer cone cosine
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotConstant"), 1.0f); // Spot attenuation Kc
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLinear"), 0.09f); // Spot attenuation Kl
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotQuadratic"), 0.032f); // Spot attenuation Kq

    // fog
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "fogColor"), 1, glm::value_ptr(glm::vec3(0.45f, 0.55f, 0.52f))); // Upload fog RGB
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity"), 0.035f); // Upload fog density

    lightShader.useShaderProgram(); // Bind light-marker shader
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), // Find its projection uniform
                       1, GL_FALSE, glm::value_ptr(projection)); // Share the same projection as the main scene
}

void initFBO()
{
    glGenFramebuffers(1, &shadowMapFBO); // Create an FBO id for the shadow map

    glGenTextures(1, &depthMapTexture); // Create a 2D texture that will store depths
    glBindTexture(GL_TEXTURE_2D, depthMapTexture); // Bind it as the active 2D texture
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, // Allocate depth-only storage
                 SHADOW_WIDTH, SHADOW_HEIGHT, 0, // Resolution of the shadow map
                 GL_DEPTH_COMPONENT, GL_FLOAT, NULL); // Float depth, no initial pixel data
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); // Nearest filtering when minifying
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); // Nearest filtering when magnifying
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f }; // Border depth = 1 → outside map counts as lit
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor); // Apply border color for clamp-to-border
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER); // S wrap: use border outside [0,1]
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER); // T wrap: use border outside [0,1]

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO); // Make the shadow FBO current
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, // Attach depth texture as the depth buffer
                           GL_TEXTURE_2D, depthMapTexture, 0); // Level 0 of depthMapTexture
    glDrawBuffer(GL_NONE); // No color attachment — depth pass only
    glReadBuffer(GL_NONE); // Disable color reads from this FBO
    glBindFramebuffer(GL_FRAMEBUFFER, 0); // Return to the default window framebuffer
}

glm::mat4 computeLightSpaceTrMatrix()
{
    glm::vec3 lightDirWorld = glm::normalize(glm::mat3(lightRotation) * lightDir); // Sun direction after Y rotation
    glm::vec3 lightPosition = lightDirWorld * 22.0f; // Place a virtual light eye along that direction
    glm::mat4 lightView = glm::lookAt(lightPosition, glm::vec3(0.0f, 1.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // View from sun toward the scene
    const GLfloat near_plane = 0.1f, far_plane = 55.0f; // Ortho near/far for the shadow frustum
    glm::mat4 lightProjection = glm::ortho(-25.0f, 25.0f, -25.0f, 25.0f, near_plane, far_plane); // Orthographic projection (directional light)
    return lightProjection * lightView; // Combined light-space transform (world → light clip)
}

void drawModel(gps::Shader& shader, gps::Model3D& object, const glm::mat4& modelMatrix, bool depthPass)
{
    shader.useShaderProgram(); // Bind the shader that will draw this object
    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), // Find this shader's model uniform
                       1, GL_FALSE, glm::value_ptr(modelMatrix)); // Upload the object's model matrix

    if (!depthPass) { // Color pass needs correct normals for lighting
        normalMatrix = glm::mat3(glm::inverseTranspose(view * modelMatrix)); // Build normal matrix in eye space
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix)); // Upload normalMatrix to basic shader
    }

    object.Draw(shader); // Issue the mesh draw calls for this model
}

void drawObjects(gps::Shader& shader, bool depthPass)
{
    // forest floor (lab ground scaled to a wide clearing)
    glm::mat4 groundModel = glm::mat4(1.0f); // Identity for the ground
    groundModel = glm::scale(groundModel, glm::vec3(1.6f, 1.0f, 1.6f)); // Widen the ground on XZ
    drawModel(shader, ground, groundModel, depthPass); // Draw the ground

    // cottage in the clearing
    glm::mat4 house = glm::mat4(1.0f); // Identity for the cottage
    house = glm::translate(house, glm::vec3(0.0f, 0.0f, -1.5f)); // Move cottage slightly back on Z
    house = glm::rotate(house, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Turn cottage 180° around Y
    house = glm::scale(house, glm::vec3(0.85f)); // Slightly shrink the cottage
    drawModel(shader, cottage, house, depthPass); // Draw the cottage

    // interactive teapot in front of the cottage
    glm::mat4 teapotModel = glm::mat4(1.0f); // Identity for the teapot
    teapotModel = glm::translate(teapotModel, teapotPos + glm::vec3(0.0f, 0.49f * teapotScale, 0.0f)); // Place teapot; lift by half height * scale
    teapotModel = glm::rotate(teapotModel, glm::radians(teapotAngle), glm::vec3(0.0f, 1.0f, 0.0f)); // Apply user yaw
    teapotModel = glm::scale(teapotModel, glm::vec3(teapotScale)); // Apply user scale
    drawModel(shader, teapot, teapotModel, depthPass); // Draw the teapot

    // forest props
    glm::mat4 bushA = glm::translate(glm::mat4(1.0f), glm::vec3(-3.2f, 0.0f, 1.8f)); // Position first bush
    bushA = glm::scale(bushA, glm::vec3(1.4f)); // Scale first bush
    drawModel(shader, bush, bushA, depthPass); // Draw first bush

    glm::mat4 bushB = glm::translate(glm::mat4(1.0f), glm::vec3(3.5f, 0.0f, 1.2f)); // Position second bush
    bushB = glm::rotate(bushB, glm::radians(50.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotate second bush
    bushB = glm::scale(bushB, glm::vec3(1.2f)); // Scale second bush
    drawModel(shader, bush, bushB, depthPass); // Draw second bush

    glm::mat4 stumpM = glm::translate(glm::mat4(1.0f), glm::vec3(-2.2f, 0.0f, 4.0f)); // Position stump
    drawModel(shader, stump, stumpM, depthPass); // Draw stump

    glm::mat4 logM = glm::translate(glm::mat4(1.0f), glm::vec3(2.8f, 0.15f, 4.5f)); // Position fallen log slightly above ground
    logM = glm::rotate(logM, glm::radians(70.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Orient the log
    logM = glm::scale(logM, glm::vec3(1.3f)); // Scale the log
    drawModel(shader, logModel, logM, depthPass); // Draw the log

    glm::mat4 rockA = glm::translate(glm::mat4(1.0f), glm::vec3(-5.0f, 0.0f, 3.0f)); // Position mossy rock
    rockA = glm::scale(rockA, glm::vec3(1.4f)); // Scale mossy rock
    drawModel(shader, mossyRock, rockA, depthPass); // Draw mossy rock

    glm::mat4 rockB = glm::translate(glm::mat4(1.0f), glm::vec3(6.0f, 0.0f, -3.5f)); // Position large rock
    rockB = glm::scale(rockB, glm::vec3(1.6f)); // Scale large rock
    drawModel(shader, rockLarge, rockB, depthPass); // Draw large rock

    // animated mushrooms near the stump
    float bob = 0.05f * std::sin(animTime * 2.0f); // Vertical bob amplitude from time
    glm::mat4 mush = glm::translate(glm::mat4(1.0f), glm::vec3(-1.7f, bob, 4.2f)); // Place mushrooms with animated Y
    mush = glm::scale(mush, glm::vec3(1.8f)); // Scale mushrooms
    drawModel(shader, mushrooms, mush, depthPass); // Draw mushrooms

    // trees with gentle wind sway (component animation)
    for (const TreeInstance& t : treeInstances) { // Iterate every placed tree
        float sway = 2.5f * std::sin(animTime * 1.2f + t.swayPhase); // Per-tree sway angle in degrees
        glm::mat4 m = glm::mat4(1.0f); // Start identity for this tree
        m = glm::translate(m, t.position); // Move to instance world position
        m = glm::rotate(m, glm::radians(t.yawDeg), glm::vec3(0.0f, 1.0f, 0.0f)); // Apply instance yaw
        m = glm::rotate(m, glm::radians(sway), glm::vec3(0.0f, 0.0f, 1.0f)); // Lean around Z for wind
        m = glm::scale(m, glm::vec3(t.scale)); // Apply instance scale
        drawModel(shader, *t.model, m, depthPass); // Draw this tree mesh with the built matrix
    }
}

void uploadFrameUniforms()
{
    myBasicShader.useShaderProgram(); // Bind basic shader for per-frame uniform updates

    view = myCamera.getViewMatrix(); // Refresh view from the latest camera pose
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view)); // Upload view matrix

    lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f)); // Build sun orbit matrix around Y
    glUniform3fv(lightDirLoc, 1, // Upload light direction...
        glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir)); // ...transformed into eye space
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor)); // Upload sun color each frame

    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPos"), // Find point-light position uniform
                 1, glm::value_ptr(pointLightPos)); // Re-upload porch lamp position

    glm::vec3 spotPos = myCamera.getPosition(); // Flashlight origin = camera eye
    glm::vec3 spotDir = myCamera.getFrontDirection(); // Flashlight aim = camera look vector
    glm::vec3 spotCol = spotEnabled ? spotLightColor : glm::vec3(0.0f); // Black color disables spot contribution
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightPos"), 1, glm::value_ptr(spotPos)); // Upload spot position
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightDir"), 1, glm::value_ptr(spotDir)); // Upload spot direction
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor"), 1, glm::value_ptr(spotCol)); // Upload spot color (or zero)

    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "fogEnabled"), fogEnabled ? 1 : 0); // Upload fog on/off flag

    applyRenderMode(); // Apply polygon mode + flatShading for the current renderMode
}

void renderScene()
{
    lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f)); // Update sun rotation for this frame
    glm::mat4 lightSpaceTrMatrix = computeLightSpaceTrMatrix(); // Build light-space matrix for shadow pass

    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT); // Match viewport to shadow-map resolution
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO); // Render into the shadow FBO
    glClear(GL_DEPTH_BUFFER_BIT); // Clear previous frame's depth map

    depthMapShader.useShaderProgram(); // Bind depth-only shader for pass 1
    glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"), // Find light-space uniform
                       1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix)); // Upload light-space matrix
    drawObjects(depthMapShader, true); // Draw whole scene from the light (depthPass = true)
    glBindFramebuffer(GL_FRAMEBUFFER, 0); // Back to the default framebuffer

    WindowDimensions dim = myWindow.getWindowDimensions(); // Read current window size for the color pass

    if (showDepthMap) { // Debug mode: visualize the shadow map (key M)
        glViewport(0, 0, dim.width, dim.height); // Full window viewport
        glClear(GL_COLOR_BUFFER_BIT); // Clear color only
        screenQuadShader.useShaderProgram(); // Bind screen-quad shader
        glActiveTexture(GL_TEXTURE0); // Use texture unit 0
        glBindTexture(GL_TEXTURE_2D, depthMapTexture); // Bind the depth texture
        glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0); // Sampler reads unit 0
        glDisable(GL_DEPTH_TEST); // 2D overlay does not need depth testing
        screenQuad.Draw(screenQuadShader); // Draw the fullscreen quad
        glEnable(GL_DEPTH_TEST); // Restore depth testing for later frames
        return; // Skip the normal lit scene this frame
    }

    glViewport(0, 0, dim.width, dim.height); // Full window for the shaded scene
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Clear color and depth for pass 2

    uploadFrameUniforms(); // Refresh view, lights, fog, render mode

    myBasicShader.useShaderProgram(); // Bind main shading program
    glUniformMatrix4fv(glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix"), // Find light-space uniform on basic
                       1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix)); // Needed to sample shadows in basic.frag
    glActiveTexture(GL_TEXTURE3); // Bind shadow map on texture unit 3
    glBindTexture(GL_TEXTURE_2D, depthMapTexture); // Attach the depth texture
    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap"), 3); // Sampler shadowMap → unit 3

    drawObjects(myBasicShader, false); // Draw the lit/textured scene (depthPass = false)

    lightShader.useShaderProgram(); // Bind shader for light marker cubes
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"), // Find light shader view uniform
                       1, GL_FALSE, glm::value_ptr(view)); // Upload current camera view

    glm::mat4 sunModel = lightRotation; // Start sun marker from the sun orbit matrix
    sunModel = glm::translate(sunModel, 8.0f * lightDir); // Offset along the (unrotated) light direction
    sunModel = glm::scale(sunModel, glm::vec3(0.18f)); // Small cube for the sun marker
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), // Find model uniform
                       1, GL_FALSE, glm::value_ptr(sunModel)); // Upload sun marker model
    glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "markerColor"), // Find marker color uniform
                 1, glm::value_ptr(glm::vec3(1.0f, 0.95f, 0.6f))); // Warm yellow sun color
    lightCube.Draw(lightShader); // Draw the sun marker cube

    glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), pointLightPos); // Place lamp marker at point-light position
    lampModel = glm::scale(lampModel, glm::vec3(0.12f)); // Smaller cube for the porch lamp
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), // Find model uniform again
                       1, GL_FALSE, glm::value_ptr(lampModel)); // Upload lamp marker model
    glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "markerColor"), // Find marker color uniform
                 1, glm::value_ptr(pointLightColor)); // Use the same warm orange as the point light
    lightCube.Draw(lightShader); // Draw the porch-lamp marker cube
}

void cleanup()
{
    glDeleteTextures(1, &depthMapTexture); // Free the shadow depth texture
    glBindFramebuffer(GL_FRAMEBUFFER, 0); // Ensure we are not bound to the shadow FBO
    glDeleteFramebuffers(1, &shadowMapFBO); // Free the shadow FBO
    myWindow.Delete(); // Destroy the GLFW window / context
}

int main(int argc, const char* argv[])
{
    try { // Window creation can throw on GLFW/GL failure
        initOpenGLWindow(); // Create window + GL context
    } catch (const std::exception& e) { // Catch init failures
        std::cerr << e.what() << std::endl; // Print the error message
        return EXIT_FAILURE; // Exit with failure code
    }

    initOpenGLState(); // Set clear color, depth test, culling, etc.
    initModels(); // Load all OBJ models and tree instances
    initShaders(); // Compile and link all shader programs
    initUniforms(); // Upload initial uniforms that do not change every frame
    initFBO(); // Create the shadow-map framebuffer
    setWindowCallbacks(); // Hook resize / keyboard / mouse callbacks
    printControls(); // Print the keybinding help text

    glCheckError(); // Report any GL errors from initialization

    while (!glfwWindowShouldClose(myWindow.getWindow())) { // Main loop until Esc / window close
        float currentFrame = static_cast<float>(glfwGetTime()); // Current time in seconds
        deltaTime = currentFrame - lastFrame; // Seconds since previous frame
        lastFrame = currentFrame; // Store for next frame's delta

        animTime += deltaTime; // Advance animation time (trees, mushrooms)
        // slow automatic sun drift for presentation
        lightAngle += 4.0f * deltaTime; // Slowly orbit the sun each frame

        processMovement(); // Apply held keys (camera, teapot, sun, collision)
        renderScene(); // Shadow pass + shaded scene (or depth debug)

        glfwPollEvents(); // Process OS/input events (fills callbacks)
        glfwSwapBuffers(myWindow.getWindow()); // Present the rendered frame
        glCheckError(); // Catch GL errors after the frame
    }

    cleanup(); // Free GL resources and destroy the window
    return EXIT_SUCCESS; // Normal exit
}
