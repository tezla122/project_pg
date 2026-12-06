cmake_minimum_required(VERSION 3.10)
project(OpenGL_Project_PG LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SRC_DIR "${CMAKE_SOURCE_DIR}")

set(SOURCES
    "${SRC_DIR}/main.cpp"
    "${SRC_DIR}/Camera.cpp"
    "${SRC_DIR}/Window.cpp"
    "${SRC_DIR}/Mesh.cpp"
    "${SRC_DIR}/Model3D.cpp"
    "${SRC_DIR}/Shader.cpp"
    "${SRC_DIR}/stb_image.cpp"
    "${SRC_DIR}/tiny_obj_loader.cpp"
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE "${SRC_DIR}")
target_compile_definitions(${PROJECT_NAME} PRIVATE GLM_ENABLE_EXPERIMENTAL)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
    glm::glm
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE gdi32)
endif()

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${SRC_DIR}/shaders"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${SRC_DIR}/objects"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/objects"
    VERBATIM
)
