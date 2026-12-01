// =============================================================================
// project_pg — Photorealistic 3D courtyard presentation (OpenGL / GLFW / GLM)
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
    glm::vec3(0.0f, 2.2f, 6.5f),
    glm::vec3(0.0f, 1.0f, 0.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

float cameraSpeed = 0.08f;
bool pressedKeys[1024];

float yaw = 0.0f;     // Euler: yaw=0 looks along -Z (course default forward)
float pitch = -15.0f; // look slightly down at the courtyard
float lastX = 512.0f;
float lastY = 384.0f;
bool firstMouse = true;
float mouseSensitivity = 0.1f;

// teapot transform (scale / translate / rotate from keyboard)
float teapotAngle = 0.0f;
float teapotScale = 1.0f;
glm::vec3 teapotPos = glm::vec3(0.0f, 0.0f, 0.0f);

// sun (directional light) angle around Y — drives shadows
float lightAngle = 35.0f;
glm::vec3 lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
glm::vec3 lightColor = glm::vec3(1.0f, 0.95f, 0.85f);

// point light (warm local lamp near the stall)
glm::vec3 pointLightPos = glm::vec3(4.2f, 1.8f, -1.5f);
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.55f, 0.2f);

// spot light follows the camera (flashlight)
glm::vec3 spotLightColor = glm::vec3(0.7f, 0.85f, 1.0f);
bool spotEnabled = true;

// render modes: 0 solid, 1 wireframe, 2 polygonal (flat), 3 smooth
int renderMode = 0;

bool fogEnabled = true;
float animAngle = 0.0f; // spin for animated globe

// Ground platform: ground.obj is ±10, drawn at scale 1 → surface y = 0, extent ±10
const float PLATFORM_HALF = 9.0f;

// simple collision: keep camera above ground and outside the textured rock
bool collisionEnabled = true;
glm::vec3 obstacleCenter = glm::vec3(-5.0f, 0.4f, 1.0f);
glm::vec3 obstacleHalf = glm::vec3(0.7f, 0.5f, 0.7f);

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// models
gps::Model3D teapot;
gps::Model3D ground;
gps::Model3D lightCube;
gps::Model3D screenQuad;

// PROJECT CODE — textured scene props only
gps::Model3D farmhouse;
gps::Model3D stall;
gps::Model3D backpack;
gps::Model3D nanosuit;
gps::Model3D rock;
gps::Model3D planet;

// shaders
gps::Shader myBasicShader;
gps::Shader depthMapShader;
gps::Shader lightShader;
gps::Shader screenQuadShader;

// =============================================================================
// COURSE / LAB BOILERPLATE — GL error helper
// =============================================================================
GLenum glCheckError_(const char *file, int line)
{
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
            case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
            case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
            case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
            case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// =============================================================================
// PROJECT CODE — simple AABB collision vs the tall rock on the platform
// =============================================================================
void resolveCameraCollision()
{
    if (!collisionEnabled) {
        return;
    }

    glm::vec3 pos = myCamera.getPosition();

    // stay above the platform surface (y = 0)
    if (pos.y < 0.4f) {
        pos.y = 0.4f;
    }

    // keep the camera roughly over the platform
    pos.x = std::max(-PLATFORM_HALF, std::min(PLATFORM_HALF, pos.x));
    pos.z = std::max(-PLATFORM_HALF, std::min(PLATFORM_HALF, pos.z));

    glm::vec3 minB = obstacleCenter - obstacleHalf;
    glm::vec3 maxB = obstacleCenter + obstacleHalf;
    const float radius = 0.35f;

    if (pos.x > minB.x - radius && pos.x < maxB.x + radius &&
        pos.y > minB.y - radius && pos.y < maxB.y + radius &&
        pos.z > minB.z - radius && pos.z < maxB.z + radius) {

        float dx = std::min(std::abs(pos.x - (minB.x - radius)), std::abs((maxB.x + radius) - pos.x));
        float dz = std::min(std::abs(pos.z - (minB.z - radius)), std::abs((maxB.z + radius) - pos.z));

        if (dx < dz) {
            if (pos.x < obstacleCenter.x) {
                pos.x = minB.x - radius;
            } else {
                pos.x = maxB.x + radius;
            }
        } else {
            if (pos.z < obstacleCenter.z) {
                pos.z = minB.z - radius;
            } else {
                pos.z = maxB.z + radius;
            }
        }
    }

    myCamera.setPosition(pos);
}

void applyRenderMode()
{
    // 0 solid + smooth, 1 wireframe, 2 polygonal (flat), 3 smooth
    if (renderMode == 1) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    } else {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    myBasicShader.useShaderProgram();
    int flat = (renderMode == 2) ? 1 : 0;
    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "flatShading"), flat);
}

void printControls()
{
    std::cout << "\n=== project_pg controls ===\n"
              << "WASD          move camera\n"
              << "Mouse         look (Euler yaw/pitch)\n"
              << "Space/Ctrl    up / down\n"
              << "Q/E           rotate teapot\n"
              << "R/F           scale teapot\n"
              << "Arrows        translate teapot\n"
              << "J/L           rotate sun (shadows)\n"
              << "1/2/3/4       solid / wireframe / polygonal / smooth\n"
              << "B             toggle fog\n"
              << "V             toggle flashlight (spot)\n"
              << "C             toggle collision\n"
              << "M             show shadow depth map\n"
              << "Esc           quit\n"
              << "===========================\n\n";
}

// =============================================================================
// COURSE / LAB BOILERPLATE — window / input callbacks
// =============================================================================
void windowResizeCallback(GLFWwindow* window, int width, int height)
{
    fprintf(stdout, "Window resized! New width: %d , and height: %d\n", width, height);
    if (height == 0) {
        height = 1;
    }
    myWindow.setWindowDimensions({ width, height });
    glViewport(0, 0, width, height);

    // PROJECT CODE — keep projection aspect ratio correct
    myBasicShader.useShaderProgram();
    projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 100.0f);
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
    lightShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"),
                       1, GL_FALSE, glm::value_ptr(projection));
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    // PROJECT CODE — one-shot toggles
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_1) { renderMode = 0; }
        if (key == GLFW_KEY_2) { renderMode = 1; }
        if (key == GLFW_KEY_3) { renderMode = 2; }
        if (key == GLFW_KEY_4) { renderMode = 3; }
        if (key == GLFW_KEY_B) { fogEnabled = !fogEnabled; }
        if (key == GLFW_KEY_V) { spotEnabled = !spotEnabled; }
        if (key == GLFW_KEY_C) { collisionEnabled = !collisionEnabled; }
        if (key == GLFW_KEY_M) { showDepthMap = !showDepthMap; }
    }

    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;
        } else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    // PROJECT CODE — mouse look updates Euler angles, then Camera::rotate
    if (firstMouse) {
        lastX = static_cast<float>(xpos);
        lastY = static_cast<float>(ypos);
        firstMouse = false;
    }

    float xoffset = static_cast<float>(xpos) - lastX;
    float yoffset = lastY - static_cast<float>(ypos);
    lastX = static_cast<float>(xpos);
    lastY = static_cast<float>(ypos);

    yaw -= xoffset * mouseSensitivity;
    pitch += yoffset * mouseSensitivity;

    if (pitch > 89.0f)  pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    myCamera.rotate(pitch, yaw);
}

void processMovement()
{
    if (pressedKeys[GLFW_KEY_W]) {
        myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
    }
    if (pressedKeys[GLFW_KEY_S]) {
        myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
    }
    if (pressedKeys[GLFW_KEY_A]) {
        myCamera.move(gps::MOVE_LEFT, cameraSpeed);
    }
    if (pressedKeys[GLFW_KEY_D]) {
        myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
    }
    // vertical move (translation along world Y)
    if (pressedKeys[GLFW_KEY_SPACE]) {
        myCamera.setPosition(myCamera.getPosition() + glm::vec3(0.0f, cameraSpeed, 0.0f));
    }
    if (pressedKeys[GLFW_KEY_LEFT_CONTROL]) {
        myCamera.setPosition(myCamera.getPosition() - glm::vec3(0.0f, cameraSpeed, 0.0f));
    }

    // teapot rotation / scale / translation (course: model matrix T * R * S)
    if (pressedKeys[GLFW_KEY_Q]) {
        teapotAngle -= 1.0f;
    }
    if (pressedKeys[GLFW_KEY_E]) {
        teapotAngle += 1.0f;
    }
    if (pressedKeys[GLFW_KEY_R]) {
        teapotScale += 0.01f;
    }
    if (pressedKeys[GLFW_KEY_F]) {
        teapotScale = std::max(0.2f, teapotScale - 0.01f);
    }
    if (pressedKeys[GLFW_KEY_LEFT]) {
        teapotPos.x -= 0.05f;
    }
    if (pressedKeys[GLFW_KEY_RIGHT]) {
        teapotPos.x += 0.05f;
    }
    if (pressedKeys[GLFW_KEY_UP]) {
        teapotPos.z -= 0.05f;
    }
    if (pressedKeys[GLFW_KEY_DOWN]) {
        teapotPos.z += 0.05f;
    }

    // rotate the directional light (and its shadow)
    if (pressedKeys[GLFW_KEY_J]) {
        lightAngle -= 1.0f;
    }
    if (pressedKeys[GLFW_KEY_L]) {
        lightAngle += 1.0f;
    }

    resolveCameraCollision();
}

// =============================================================================
// COURSE / LAB BOILERPLATE — init window / GL state / models / shaders / FBO
// =============================================================================
void initOpenGLWindow()
{
    myWindow.Create(1024, 768, "PG Project — Courtyard");
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void setWindowCallbacks()
{
    glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
}

void initOpenGLState()
{
    glClearColor(0.55f, 0.65f, 0.75f, 1.0f); // fog-friendly sky tint
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
}

void initModels()
{
    teapot.LoadModel("objects/teapot/teapot20segUT.obj", "objects/teapot/");
    ground.LoadModel("objects/ground/ground.obj", "objects/ground/");
    lightCube.LoadModel("objects/cube/cube.obj", "objects/cube/");
    screenQuad.LoadModel("objects/quad/quad.obj", "objects/quad/");

    // PROJECT CODE — textured props (lab + LearnOpenGL)
    farmhouse.LoadModel("objects/farmhouse/Farmhouse.obj", "objects/farmhouse/");
    stall.LoadModel("objects/stall/stall.obj", "objects/stall/");
    backpack.LoadModel("objects/backpack/backpack.obj", "objects/backpack/");
    nanosuit.LoadModel("objects/nanosuit/nanosuit.obj", "objects/nanosuit/");
    rock.LoadModel("objects/rock/rock.obj", "objects/rock/");
    planet.LoadModel("objects/planet/planet.obj", "objects/planet/");

    // align Euler camera with initial yaw/pitch
    myCamera.rotate(pitch, yaw);
}

void initShaders()
{
    myBasicShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
    depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
    lightShader.loadShader("shaders/lightCube.vert", "shaders/lightCube.frag");
    screenQuadShader.loadShader("shaders/screenQuad.vert", "shaders/screenQuad.frag");
}

void initUniforms()
{
    myBasicShader.useShaderProgram();

    model = glm::mat4(1.0f);
    modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

    view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

    projection = glm::perspective(
        glm::radians(45.0f),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        0.1f, 100.0f);
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    // PROJECT CODE — point light attenuation constants
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(pointLightPos));
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(pointLightColor));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointConstant"), 1.0f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointLinear"), 0.14f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointQuadratic"), 0.07f);

    // PROJECT CODE — spot light cone (cosines of 12.5° and 17.5°)
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor"), 1, glm::value_ptr(spotLightColor));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotCutoff"), std::cos(glm::radians(12.5f)));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotOuterCutoff"), std::cos(glm::radians(17.5f)));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotConstant"), 1.0f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLinear"), 0.09f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotQuadratic"), 0.032f);

    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "fogColor"), 1, glm::value_ptr(glm::vec3(0.55f, 0.65f, 0.75f)));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity"), 0.045f);

    lightShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"),
                       1, GL_FALSE, glm::value_ptr(projection));
}

void initFBO()
{
    // COURSE / LAB BOILERPLATE — shadow map FBO (Lab 9)
    glGenFramebuffers(1, &shadowMapFBO);

    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,
                 SHADOW_WIDTH, SHADOW_HEIGHT, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

glm::mat4 computeLightSpaceTrMatrix()
{
    // COURSE / LAB BOILERPLATE — orthographic light camera for directional shadows
    glm::vec3 lightDirWorld = glm::normalize(glm::mat3(lightRotation) * lightDir);
    glm::vec3 lightPosition = lightDirWorld * 18.0f;
    glm::mat4 lightView = glm::lookAt(lightPosition, glm::vec3(0.0f, 1.0f, -2.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const GLfloat near_plane = 0.1f, far_plane = 45.0f;
    glm::mat4 lightProjection = glm::ortho(-20.0f, 20.0f, -20.0f, 20.0f, near_plane, far_plane);
    return lightProjection * lightView;
}

// =============================================================================
// PROJECT CODE — draw one mesh with optional default material textures
// =============================================================================
void drawModel(gps::Shader& shader, gps::Model3D& object, const glm::mat4& modelMatrix, bool depthPass)
{
    shader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"),
                       1, GL_FALSE, glm::value_ptr(modelMatrix));

    if (!depthPass) {
        normalMatrix = glm::mat3(glm::inverseTranspose(view * modelMatrix));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
    }

    object.Draw(shader);
}

void drawObjects(gps::Shader& shader, bool depthPass)
{
    // =========================================================================
    // PROJECT CODE — textured props only, on platform y=0 (±10)
    // =========================================================================

    glm::mat4 groundModel = glm::mat4(1.0f);
    drawModel(shader, ground, groundModel, depthPass);

    // teapot — minY ≈ -0.49
    glm::mat4 teapotModel = glm::mat4(1.0f);
    teapotModel = glm::translate(teapotModel, teapotPos + glm::vec3(0.0f, 0.49f * teapotScale, 0.0f));
    teapotModel = glm::rotate(teapotModel, glm::radians(teapotAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    teapotModel = glm::scale(teapotModel, glm::vec3(teapotScale));
    drawModel(shader, teapot, teapotModel, depthPass);

    // farmhouse
    glm::mat4 house = glm::mat4(1.0f);
    house = glm::translate(house, glm::vec3(0.5f, 0.0f, -5.5f));
    house = glm::rotate(house, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    house = glm::scale(house, glm::vec3(0.14f));
    drawModel(shader, farmhouse, house, depthPass);

    // market stall
    glm::mat4 stallM = glm::mat4(1.0f);
    stallM = glm::translate(stallM, glm::vec3(5.0f, 0.07f, -2.0f));
    stallM = glm::rotate(stallM, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    stallM = glm::scale(stallM, glm::vec3(0.35f));
    drawModel(shader, stall, stallM, depthPass);

    // nanosuit — feet at minY=-1
    const float suitScale = 0.9f;
    glm::mat4 suit = glm::mat4(1.0f);
    suit = glm::translate(suit, glm::vec3(3.5f, 1.0f * suitScale, 1.5f));
    suit = glm::rotate(suit, glm::radians(-30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    suit = glm::scale(suit, glm::vec3(suitScale));
    drawModel(shader, nanosuit, suit, depthPass);

    // backpack — minY≈-1.74
    const float packScale = 0.22f;
    glm::mat4 pack = glm::mat4(1.0f);
    pack = glm::translate(pack, glm::vec3(-1.4f, 1.74f * packScale, 1.5f));
    pack = glm::rotate(pack, glm::radians(35.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    pack = glm::scale(pack, glm::vec3(packScale));
    drawModel(shader, backpack, pack, depthPass);

    // textured rock (also used for collision)
    const float rockScale = 0.45f;
    glm::mat4 rockA = glm::mat4(1.0f);
    rockA = glm::translate(rockA, glm::vec3(obstacleCenter.x, 0.31f * rockScale, obstacleCenter.z));
    rockA = glm::scale(rockA, glm::vec3(rockScale));
    drawModel(shader, rock, rockA, depthPass);

    // spinning globe on top of the rock — minY≈-3.38
    const float globeScale = 0.16f;
    glm::mat4 globe = glm::mat4(1.0f);
    globe = glm::translate(globe, glm::vec3(obstacleCenter.x, 0.7f + 3.38f * globeScale, obstacleCenter.z));
    globe = glm::rotate(globe, glm::radians(animAngle * 0.25f), glm::vec3(0.0f, 1.0f, 0.0f));
    globe = glm::scale(globe, glm::vec3(globeScale));
    drawModel(shader, planet, globe, depthPass);
}

void uploadFrameUniforms()
{
    myBasicShader.useShaderProgram();

    view = myCamera.getViewMatrix();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    glUniform3fv(lightDirLoc, 1,
        glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPos"),
                 1, glm::value_ptr(pointLightPos));

    // flashlight: origin = camera, direction = camera front
    glm::vec3 spotPos = myCamera.getPosition();
    glm::vec3 spotDir = myCamera.getFrontDirection();
    glm::vec3 spotCol = spotEnabled ? spotLightColor : glm::vec3(0.0f);
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightPos"), 1, glm::value_ptr(spotPos));
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightDir"), 1, glm::value_ptr(spotDir));
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor"), 1, glm::value_ptr(spotCol));

    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "fogEnabled"), fogEnabled ? 1 : 0);

    applyRenderMode();
}

void renderScene()
{
    lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    glm::mat4 lightSpaceTrMatrix = computeLightSpaceTrMatrix();

    // --- Pass 1: depth map from the sun (COURSE shadow mapping) ---
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);

    depthMapShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"),
                       1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));
    drawObjects(depthMapShader, true);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    WindowDimensions dim = myWindow.getWindowDimensions();

    if (showDepthMap) {
        // COURSE — debug view of the shadow map
        glViewport(0, 0, dim.width, dim.height);
        glClear(GL_COLOR_BUFFER_BIT);
        screenQuadShader.useShaderProgram();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, depthMapTexture);
        glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);
        glDisable(GL_DEPTH_TEST);
        screenQuad.Draw(screenQuadShader);
        glEnable(GL_DEPTH_TEST);
        return;
    }

    // --- Pass 2: shaded scene ---
    glViewport(0, 0, dim.width, dim.height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    uploadFrameUniforms();

    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix"),
                       1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap"), 3);

    drawObjects(myBasicShader, false);

    // light markers (sun + point lantern)
    lightShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"),
                       1, GL_FALSE, glm::value_ptr(view));

    // sun marker
    glm::mat4 sunModel = lightRotation;
    sunModel = glm::translate(sunModel, 6.0f * lightDir);
    sunModel = glm::scale(sunModel, glm::vec3(0.15f));
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"),
                       1, GL_FALSE, glm::value_ptr(sunModel));
    glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "markerColor"),
                 1, glm::value_ptr(glm::vec3(1.0f, 0.95f, 0.6f)));
    lightCube.Draw(lightShader);

    // point light marker
    glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), pointLightPos);
    lampModel = glm::scale(lampModel, glm::vec3(0.12f));
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"),
                       1, GL_FALSE, glm::value_ptr(lampModel));
    glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "markerColor"),
                 1, glm::value_ptr(pointLightColor));
    lightCube.Draw(lightShader);
}

void cleanup()
{
    glDeleteTextures(1, &depthMapTexture);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &shadowMapFBO);
    myWindow.Delete();
}

int main(int argc, const char* argv[])
{
    try {
        initOpenGLWindow();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    initOpenGLState();
    initModels();
    initShaders();
    initUniforms();
    initFBO();
    setWindowCallbacks();
    printControls();

    glCheckError();

    while (!glfwWindowShouldClose(myWindow.getWindow())) {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // PROJECT CODE — globe spin
        animAngle += 40.0f * deltaTime;

        processMovement();
        renderScene();

        glfwPollEvents();
        glfwSwapBuffers(myWindow.getWindow());
        glCheckError();
    }

    cleanup();
    return EXIT_SUCCESS;
}
