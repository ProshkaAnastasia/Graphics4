cmake_minimum_required(VERSION 3.10)
project(TrianglePointsSampling)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13")
endif()

find_package(OpenGL REQUIRED)

if(APPLE)
    set(GLFW_DIR "/opt/homebrew/opt/glfw")
    set(GLM_DIR "/opt/homebrew/opt/glm")
    
    set(GLFW_INCLUDE_DIR "${GLFW_DIR}/include")
    set(GLM_INCLUDE_DIR "${GLM_DIR}/include")
    
    if(EXISTS "${GLFW_DIR}/lib/libglfw.a")
        set(GLFW_LIBRARY "${GLFW_DIR}/lib/libglfw.a")
    else()
        set(GLFW_LIBRARY "${GLFW_DIR}/lib/libglfw.dylib")
    endif()
endif()

add_executable(triangle_sampling
    src/main.cpp
    src/circle_generator.cpp
    src/triangle_generator.cpp
    src/visualization.cpp
    src/sphere_generator.cpp
    src/cosine_sphere_generator.cpp
    src/task_manager.cpp
)

target_include_directories(triangle_sampling PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${GLFW_INCLUDE_DIR}
    ${GLM_INCLUDE_DIR}
    ${OPENGL_INCLUDE_DIR}
)

target_link_libraries(triangle_sampling PRIVATE
    ${OPENGL_LIBRARIES}
    ${GLFW_LIBRARY}
    "-framework Cocoa"
    "-framework IOKit"
    "-framework CoreVideo"
    "-framework CoreFoundation"
)

target_compile_options(triangle_sampling PRIVATE 
    -O2 -Wall -Wextra -Wno-unused-parameter
)
