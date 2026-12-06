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

gps::Camera myCamera(
    glm::vec3(0.0f, 2.4f, 10.0f),
    glm::vec3(0.0f, 1.2f, 0.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

float cameraSpeed = 0.1f;
bool pressedKeys[1024];

float yaw = 0.0f;
float pitch = -8.0f;
float lastX = 512.0f;
float lastY = 384.0f;
bool firstMouse = true;
float mouseSensitivity = 0.1f;

float teapotAngle = 0.0f;
float teapotScale = 0.85f;
glm::vec3 teapotPos = glm::vec3(1.6f, 0.0f, 3.2f);

float lightAngle = 40.0f;
glm::vec3 lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
glm::vec3 lightColor = glm::vec3(1.0f, 0.96f, 0.88f);

glm::vec3 pointLightPos = glm::vec3(0.0f, 2.4f, 2.2f);
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.55f, 0.22f);

glm::vec3 spotLightColor = glm::vec3(0.7f, 0.85f, 1.0f);
bool spotEnabled = true;

int renderMode = 0;

bool fogEnabled = true;
float animTime = 0.0f;

const float PLATFORM_HALF = 14.0f;
bool collisionEnabled = true;
glm::vec3 cottageCenter = glm::vec3(0.0f, 1.5f, -1.5f);
glm::vec3 cottageHalf = glm::vec3(3.2f, 2.0f, 3.0f);

float deltaTime = 0.0f;
float lastFrame = 0.0f;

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

void resolveCameraCollision()
{
    if (!collisionEnabled) {
        return;
    }

    glm::vec3 pos = myCamera.getPosition();

    if (pos.y < 0.5f) {
        pos.y = 0.5f;
    }

    pos.x = std::max(-PLATFORM_HALF, std::min(PLATFORM_HALF, pos.x));
    pos.z = std::max(-PLATFORM_HALF, std::min(PLATFORM_HALF, pos.z));

    glm::vec3 minB = cottageCenter - cottageHalf;
    glm::vec3 maxB = cottageCenter + cottageHalf;
    const float radius = 0.4f;

    if (pos.x > minB.x - radius && pos.x < maxB.x + radius &&
        pos.y > minB.y - radius && pos.y < maxB.y + radius &&
        pos.z > minB.z - radius && pos.z < maxB.z + radius) {

        float dx = std::min(std::abs(pos.x - (minB.x - radius)), std::abs((maxB.x + radius) - pos.x));
        float dz = std::min(std::abs(pos.z - (minB.z - radius)), std::abs((maxB.z + radius) - pos.z));

        if (dx < dz) {
            pos.x = (pos.x < cottageCenter.x) ? (minB.x - radius) : (maxB.x + radius);
        } else {
            pos.z = (pos.z < cottageCenter.z) ? (minB.z - radius) : (maxB.z + radius);
        }
    }

    myCamera.setPosition(pos);
}

void applyRenderMode()
{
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
    std::cout << "\n=== project_pg — Cottage in the Woods ===\n"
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
              << "=========================================\n\n";
}

void windowResizeCallback(GLFWwindow* window, int width, int height)
{
    fprintf(stdout, "Window resized! New width: %d , and height: %d\n", width, height);
    if (height == 0) {
        height = 1;
    }
    myWindow.setWindowDimensions({ width, height });
    glViewport(0, 0, width, height);

    myBasicShader.useShaderProgram();
    projection = glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 200.0f);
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
    if (pressedKeys[GLFW_KEY_SPACE]) {
        myCamera.setPosition(myCamera.getPosition() + glm::vec3(0.0f, cameraSpeed, 0.0f));
    }
    if (pressedKeys[GLFW_KEY_LEFT_CONTROL]) {
        myCamera.setPosition(myCamera.getPosition() - glm::vec3(0.0f, cameraSpeed, 0.0f));
    }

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

    if (pressedKeys[GLFW_KEY_J]) {
        lightAngle -= 1.0f;
    }
    if (pressedKeys[GLFW_KEY_L]) {
        lightAngle += 1.0f;
    }

    resolveCameraCollision();
}

void initOpenGLWindow()
{
    myWindow.Create(1024, 768, "PG Project — Cottage in the Woods");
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
    glClearColor(0.45f, 0.55f, 0.52f, 1.0f);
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

    cottage.LoadModel("objects/cottage/cottage-house.obj", "objects/cottage/");
    pineTall.LoadModel("objects/forest/pine_tall.obj", "objects/forest/");
    pineMedium.LoadModel("objects/forest/pine_medium.obj", "objects/forest/");
    pineSmall.LoadModel("objects/forest/pine_small.obj", "objects/forest/");
    birch.LoadModel("objects/forest/birch.obj", "objects/forest/");
    roundTree.LoadModel("objects/forest/round_large.obj", "objects/forest/");
    bush.LoadModel("objects/forest/bush.obj", "objects/forest/");
    stump.LoadModel("objects/forest/stump.obj", "objects/forest/");
    logModel.LoadModel("objects/forest/log.obj", "objects/forest/");
    mossyRock.LoadModel("objects/forest/rock_mossy.obj", "objects/forest/");
    rockLarge.LoadModel("objects/forest/rock_large.obj", "objects/forest/");
    mushrooms.LoadModel("objects/forest/mushrooms.obj", "objects/forest/");
    deadTree.LoadModel("objects/forest/dead_tree.obj", "objects/forest/");

    treeInstances = {
        { &pineTall,   glm::vec3(-8.0f, 0.0f, -6.0f),  15.0f, 1.15f, 0.2f },
        { &pineTall,   glm::vec3( 8.5f, 0.0f, -5.5f), -20.0f, 1.25f, 1.1f },
        { &pineTall,   glm::vec3(-10.0f,0.0f,  2.0f),  40.0f, 1.05f, 2.0f },
        { &pineMedium, glm::vec3( 9.5f, 0.0f,  3.5f), -55.0f, 1.20f, 0.7f },
        { &pineMedium, glm::vec3(-6.5f, 0.0f,  8.0f),  80.0f, 1.10f, 1.6f },
        { &pineSmall,  glm::vec3( 5.5f, 0.0f,  8.5f), -10.0f, 1.00f, 0.4f },
        { &birch,      glm::vec3(-4.0f, 0.0f, -9.0f),  25.0f, 1.00f, 1.3f },
        { &birch,      glm::vec3( 3.5f, 0.0f, -10.0f),-35.0f, 0.95f, 2.2f },
        { &roundTree,  glm::vec3(-11.0f,0.0f, -2.5f),  60.0f, 1.10f, 0.9f },
        { &roundTree,  glm::vec3( 11.0f,0.0f, -1.0f), -70.0f, 1.05f, 1.8f },
        { &deadTree,   glm::vec3(-2.5f, 0.0f,  9.5f), 120.0f, 1.00f, 0.0f },
        { &pineTall,   glm::vec3( 0.0f, 0.0f,-12.0f),   5.0f, 1.35f, 1.4f },
        { &pineMedium, glm::vec3(-12.0f,0.0f,  6.5f),  95.0f, 1.15f, 0.5f },
        { &pineSmall,  glm::vec3( 12.0f,0.0f,  7.0f), -90.0f, 1.05f, 2.5f },
    };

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
        0.1f, 200.0f);
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(pointLightPos));
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(pointLightColor));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointConstant"), 1.0f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointLinear"), 0.09f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "pointQuadratic"), 0.032f);

    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor"), 1, glm::value_ptr(spotLightColor));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotCutoff"), std::cos(glm::radians(12.5f)));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotOuterCutoff"), std::cos(glm::radians(17.5f)));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotConstant"), 1.0f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLinear"), 0.09f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotQuadratic"), 0.032f);

    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "fogColor"), 1, glm::value_ptr(glm::vec3(0.45f, 0.55f, 0.52f)));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity"), 0.035f);

    lightShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"),
                       1, GL_FALSE, glm::value_ptr(projection));
}

void initFBO()
{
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
    glm::vec3 lightDirWorld = glm::normalize(glm::mat3(lightRotation) * lightDir);
    glm::vec3 lightPosition = lightDirWorld * 22.0f;
    glm::mat4 lightView = glm::lookAt(lightPosition, glm::vec3(0.0f, 1.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const GLfloat near_plane = 0.1f, far_plane = 55.0f;
    glm::mat4 lightProjection = glm::ortho(-25.0f, 25.0f, -25.0f, 25.0f, near_plane, far_plane);
    return lightProjection * lightView;
}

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

    glm::mat4 groundModel = glm::mat4(1.0f);
    groundModel = glm::scale(groundModel, glm::vec3(1.6f, 1.0f, 1.6f));
    drawModel(shader, ground, groundModel, depthPass);

    glm::mat4 house = glm::mat4(1.0f);
    house = glm::translate(house, glm::vec3(0.0f, 0.0f, -1.5f));
    house = glm::rotate(house, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    house = glm::scale(house, glm::vec3(0.85f));
    drawModel(shader, cottage, house, depthPass);

    glm::mat4 teapotModel = glm::mat4(1.0f);
    teapotModel = glm::translate(teapotModel, teapotPos + glm::vec3(0.0f, 0.49f * teapotScale, 0.0f));
    teapotModel = glm::rotate(teapotModel, glm::radians(teapotAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    teapotModel = glm::scale(teapotModel, glm::vec3(teapotScale));
    drawModel(shader, teapot, teapotModel, depthPass);

    glm::mat4 bushA = glm::translate(glm::mat4(1.0f), glm::vec3(-3.2f, 0.0f, 1.8f));
    bushA = glm::scale(bushA, glm::vec3(1.4f));
    drawModel(shader, bush, bushA, depthPass);

    glm::mat4 bushB = glm::translate(glm::mat4(1.0f), glm::vec3(3.5f, 0.0f, 1.2f));
    bushB = glm::rotate(bushB, glm::radians(50.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    bushB = glm::scale(bushB, glm::vec3(1.2f));
    drawModel(shader, bush, bushB, depthPass);

    glm::mat4 stumpM = glm::translate(glm::mat4(1.0f), glm::vec3(-2.2f, 0.0f, 4.0f));
    drawModel(shader, stump, stumpM, depthPass);

    glm::mat4 logM = glm::translate(glm::mat4(1.0f), glm::vec3(2.8f, 0.15f, 4.5f));
    logM = glm::rotate(logM, glm::radians(70.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    logM = glm::scale(logM, glm::vec3(1.3f));
    drawModel(shader, logModel, logM, depthPass);

    glm::mat4 rockA = glm::translate(glm::mat4(1.0f), glm::vec3(-5.0f, 0.0f, 3.0f));
    rockA = glm::scale(rockA, glm::vec3(1.4f));
    drawModel(shader, mossyRock, rockA, depthPass);

    glm::mat4 rockB = glm::translate(glm::mat4(1.0f), glm::vec3(6.0f, 0.0f, -3.5f));
    rockB = glm::scale(rockB, glm::vec3(1.6f));
    drawModel(shader, rockLarge, rockB, depthPass);

    float bob = 0.05f * std::sin(animTime * 2.0f);
    glm::mat4 mush = glm::translate(glm::mat4(1.0f), glm::vec3(-1.7f, bob, 4.2f));
    mush = glm::scale(mush, glm::vec3(1.8f));
    drawModel(shader, mushrooms, mush, depthPass);

    for (const TreeInstance& t : treeInstances) {
        float sway = 2.5f * std::sin(animTime * 1.2f + t.swayPhase);
        glm::mat4 m = glm::mat4(1.0f);
        m = glm::translate(m, t.position);
        m = glm::rotate(m, glm::radians(t.yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::rotate(m, glm::radians(sway), glm::vec3(0.0f, 0.0f, 1.0f));
        m = glm::scale(m, glm::vec3(t.scale));
        drawModel(shader, *t.model, m, depthPass);
    }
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

    lightShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"),
                       1, GL_FALSE, glm::value_ptr(view));

    glm::mat4 sunModel = lightRotation;
    sunModel = glm::translate(sunModel, 8.0f * lightDir);
    sunModel = glm::scale(sunModel, glm::vec3(0.18f));
    glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"),
                       1, GL_FALSE, glm::value_ptr(sunModel));
    glUniform3fv(glGetUniformLocation(lightShader.shaderProgram, "markerColor"),
                 1, glm::value_ptr(glm::vec3(1.0f, 0.95f, 0.6f)));
    lightCube.Draw(lightShader);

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

        animTime += deltaTime;

        lightAngle += 4.0f * deltaTime;

        processMovement();
        renderScene();

        glfwPollEvents();
        glfwSwapBuffers(myWindow.getWindow());
        glCheckError();
    }

    cleanup();
    return EXIT_SUCCESS;
}
