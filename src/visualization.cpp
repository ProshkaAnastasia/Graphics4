#include "visualization.h"
#include "shape_generator.h"
#include "triangle_generator.h"
#include "circle_generator.h"
#include "sphere_generator.h"
#include "cosine_sphere_generator.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <algorithm>
#include <cmath>

#ifdef __APPLE__
    #include <OpenGL/gl3.h>
    #include <OpenGL/gl3ext.h>
#else
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

Visualization* g_visualization = nullptr;

void framebuffer_size_callback(GLFWwindow* /* window */, int width, int height) {
    glViewport(0, 0, width, height);
    if (g_visualization) {
        g_visualization->width = width;
        g_visualization->height = height;
    }
}

void key_callback(GLFWwindow* window, int key, int /* scancode */, int action, int /* mods */) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }
    if (key == GLFW_KEY_R && action == GLFW_PRESS && g_visualization) {
        g_visualization->rotationX = 0;
        g_visualization->rotationY = 0;
        g_visualization->zoom = 1.0f;
    }
}

void scroll_callback(GLFWwindow* /* window */, double /* xoffset */, double yoffset) {
    if (g_visualization) {
        g_visualization->zoom += yoffset * 0.05f;
        g_visualization->zoom = glm::clamp(g_visualization->zoom, 0.1f, 10.0f);
    }
}

Visualization::Visualization() {}

Visualization::~Visualization() {
    cleanup();
}

bool Visualization::init(int w, int h) {
    width = w;
    height = h;
    
    if (!glfwInit()) {
        std::cerr << "Ошибка инициализации GLFW" << std::endl;
        return false;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    
    window = glfwCreateWindow(width, height, "Shape Sampling - Triangle & Circle", nullptr, nullptr);
    if (!window) {
        std::cerr << "Ошибка создания окна GLFW" << std::endl;
        glfwTerminate();
        return false;
    }
    
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSwapInterval(1);
    
    g_visualization = this;
    
    glViewport(0, 0, width, height);
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_PROGRAM_POINT_SIZE);
    
    setupShaders();
    
    return true;
}

void Visualization::setupShaders() {
    const char* vertexShader = R"(
        #version 330 core
        layout (location = 0) in vec3 position;
        
        uniform mat4 projection;
        uniform mat4 view;
        uniform mat4 model;
        uniform float pointSize;
        
        void main() {
            gl_Position = projection * view * model * vec4(position, 1.0);
            gl_PointSize = pointSize;
        }
    )";
    
    const char* fragmentShader = R"(
        #version 330 core
        out vec4 FragColor;
        
        uniform vec4 color;
        uniform bool isPoint;
        
        void main() {
            if (isPoint) {
                vec2 coord = gl_PointCoord - vec2(0.5);
                float dist = length(coord);
                if (dist > 0.5)
                    discard;
            }
            FragColor = color;
        }
    )";
    
    unsigned int vertex = compileShader(vertexShader, GL_VERTEX_SHADER);
    unsigned int fragment = compileShader(fragmentShader, GL_FRAGMENT_SHADER);
    
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertex);
    glAttachShader(shaderProgram, fragment);
    glLinkProgram(shaderProgram);
    
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

unsigned int Visualization::compileShader(const char* source, int type) {
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    return shader;
}

void Visualization::drawLine(glm::vec3 from, glm::vec3 to, glm::vec3 color, float thickness) {
    float vertices[] = {
        from.x, from.y, from.z,
        to.x, to.y, to.z
    };
    
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), color.x, color.y, color.z, 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 1.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 0);
    glLineWidth(thickness);
    glDrawArrays(GL_LINES, 0, 2);
    glLineWidth(1.0f);
    
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void Visualization::drawPoint(glm::vec3 pos, glm::vec3 color, float size) {
    float vertex[] = {pos.x, pos.y, pos.z};
    
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertex), vertex, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), color.x, color.y, color.z, 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), size);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 1);
    glDrawArrays(GL_POINTS, 0, 1);
    
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void Visualization::drawText(glm::vec3 pos, const std::string& text, glm::vec3 color) {
    float offset = 0.15f;
    float pointSize = 3.0f;
    
    if (text == "X") {
        drawPoint(pos + glm::vec3(-offset, offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(0, 0, 0), color, pointSize);
        drawPoint(pos + glm::vec3(offset, -offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(offset, offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(-offset, -offset, 0), color, pointSize);
    } else if (text == "Y") {
        drawPoint(pos + glm::vec3(-offset, offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(0, 0, 0), color, pointSize);
        drawPoint(pos + glm::vec3(offset, offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(0, -offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(0, -offset*2, 0), color, pointSize);
    } else if (text == "Z") {
        drawPoint(pos + glm::vec3(-offset, offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(0, offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(offset, offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(0, 0, 0), color, pointSize);
        drawPoint(pos + glm::vec3(-offset, -offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(0, -offset, 0), color, pointSize);
        drawPoint(pos + glm::vec3(offset, -offset, 0), color, pointSize);
    }
}

void Visualization::renderAxes(float maxCoord) {
    glm::mat4 model = glm::mat4(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

    // Длина осей с запасом
    float axisLength = std::max(4.0f, maxCoord * 1.3f);
    float arrowOffset = axisLength * 0.93f;   // Где начинается стрелка
    float arrowSize   = axisLength * 0.07f;   // Размер "пера" стрелки

    // ===== X-ОСЬ (КРАСНАЯ) =====
    // Основная линия — толще
    drawLine(glm::vec3(-axisLength, 0, 0), glm::vec3(axisLength, 0, 0), glm::vec3(1, 0, 0), 6.0f);

    // Стрелка на конце (крест + "перо")
    drawLine(glm::vec3(axisLength, 0, 0), glm::vec3(arrowOffset,  arrowSize, 0), glm::vec3(1, 0, 0), 5.0f);
    drawLine(glm::vec3(axisLength, 0, 0), glm::vec3(arrowOffset, -arrowSize, 0), glm::vec3(1, 0, 0), 5.0f);
    drawLine(glm::vec3(axisLength, 0, 0), glm::vec3(arrowOffset, 0,  arrowSize), glm::vec3(1, 0, 0), 5.0f);
    drawLine(glm::vec3(axisLength, 0, 0), glm::vec3(arrowOffset, 0, -arrowSize), glm::vec3(1, 0, 0), 5.0f);

    // Метка и надпись X
    glm::vec3 xLabelPos = glm::vec3(axisLength + arrowSize * 2.0f, arrowSize * 1.5f, 0.0f);
    drawText(xLabelPos, "X", glm::vec3(1, 0, 0));

    // ===== Y-ОСЬ (ЗЕЛЁНАЯ) =====
    drawLine(glm::vec3(0, -axisLength, 0), glm::vec3(0, axisLength, 0), glm::vec3(0, 1, 0), 6.0f);

    drawLine(glm::vec3(0, axisLength, 0), glm::vec3( arrowSize, arrowOffset, 0), glm::vec3(0, 1, 0), 5.0f);
    drawLine(glm::vec3(0, axisLength, 0), glm::vec3(-arrowSize, arrowOffset, 0), glm::vec3(0, 1, 0), 5.0f);
    drawLine(glm::vec3(0, axisLength, 0), glm::vec3(0, arrowOffset,  arrowSize), glm::vec3(0, 1, 0), 5.0f);
    drawLine(glm::vec3(0, axisLength, 0), glm::vec3(0, arrowOffset, -arrowSize), glm::vec3(0, 1, 0), 5.0f);

    glm::vec3 yLabelPos = glm::vec3(arrowSize * 1.5f, axisLength + arrowSize * 2.0f, 0.0f);
    drawText(yLabelPos, "Y", glm::vec3(0, 1, 0));

    // ===== Z-ОСЬ (СИНЯЯ) =====
    drawLine(glm::vec3(0, 0, -axisLength), glm::vec3(0, 0, axisLength), glm::vec3(0, 0, 1), 6.0f);

    drawLine(glm::vec3(0, 0, axisLength), glm::vec3( arrowSize, 0, arrowOffset), glm::vec3(0, 0, 1), 5.0f);
    drawLine(glm::vec3(0, 0, axisLength), glm::vec3(-arrowSize, 0, arrowOffset), glm::vec3(0, 0, 1), 5.0f);
    drawLine(glm::vec3(0, 0, axisLength), glm::vec3(0,  arrowSize, arrowOffset), glm::vec3(0, 0, 1), 5.0f);
    drawLine(glm::vec3(0, 0, axisLength), glm::vec3(0, -arrowSize, arrowOffset), glm::vec3(0, 0, 1), 5.0f);

    glm::vec3 zLabelPos = glm::vec3(0.0f, arrowSize * 1.5f, axisLength + arrowSize * 2.0f);
    drawText(zLabelPos, "Z", glm::vec3(0, 0, 1));

    // Начало координат
    drawPoint(glm::vec3(0, 0, 0), glm::vec3(0.15f, 0.15f, 0.15f), 9.0f);

    // ===== ОТМЕТКИ МАСШТАБА =====
    // Делаем 8 делений в каждую сторону, но завязаны на axisLength
    int ticksPerSide = 4;
    float step = axisLength / ticksPerSide;

    for (int i = -ticksPerSide; i <= ticksPerSide; ++i) {
        if (i == 0) continue;
        float pos = step * i;

        // Отметки на X (маленькие поперечные штрихи в плоскостях XY и XZ)
        drawLine(glm::vec3(pos, -0.12f, 0), glm::vec3(pos, 0.12f, 0), glm::vec3(1.0f, 0.7f, 0.7f), 3.0f);
        drawLine(glm::vec3(pos, 0, -0.12f), glm::vec3(pos, 0, 0.12f), glm::vec3(1.0f, 0.7f, 0.7f), 3.0f);

        // Отметки на Y
        drawLine(glm::vec3(-0.12f, pos, 0), glm::vec3(0.12f, pos, 0), glm::vec3(0.7f, 1.0f, 0.7f), 3.0f);
        drawLine(glm::vec3(0, pos, -0.12f), glm::vec3(0, pos, 0.12f), glm::vec3(0.7f, 1.0f, 0.7f), 3.0f);

        // Отметки на Z
        drawLine(glm::vec3(-0.12f, 0, pos), glm::vec3(0.12f, 0, pos), glm::vec3(0.7f, 0.7f, 1.0f), 3.0f);
        drawLine(glm::vec3(0, -0.12f, pos), glm::vec3(0, 0.12f, pos), glm::vec3(0.7f, 0.7f, 1.0f), 3.0f);
    }
}

void Visualization::renderTriangle(const Triangle& tri) {
    float vertices[] = {
        tri.p1.x, tri.p1.y, tri.p1.z,
        tri.p2.x, tri.p2.y, tri.p2.z,
        tri.p3.x, tri.p3.y, tri.p3.z,
    };
    
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.2f, 0.7f, 1.0f, 0.8f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 1.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 0);
    glLineWidth(3.0f);
    glDrawArrays(GL_LINE_LOOP, 0, 3);
    glLineWidth(1.0f);
    
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.0f, 0.0f, 0.0f, 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 8.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 1);
    glDrawArrays(GL_POINTS, 0, 3);
    
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void Visualization::renderCircle(const Circle& circle) {
    const int segments = 64;
    std::vector<float> circleVertices;
    
    // Вычисляем локальные оси в плоскости круга
    glm::vec3 n = glm::normalize(circle.normal);
    glm::vec3 arbitrary = (std::abs(n.x) < 0.9f) ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 localX = glm::normalize(glm::cross(n, arbitrary));
    glm::vec3 localY = glm::normalize(glm::cross(n, localX));
    
    for (int i = 0; i <= segments; ++i) {
        float angle = 2.0f * static_cast<float>(M_PI) * i / segments;
        float x = circle.radius * std::cos(angle);
        float y = circle.radius * std::sin(angle);
        
        glm::vec3 point = circle.center + x * localX + y * localY;
        circleVertices.push_back(point.x);
        circleVertices.push_back(point.y);
        circleVertices.push_back(point.z);
    }
    
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, circleVertices.size() * sizeof(float), circleVertices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.2f, 0.7f, 1.0f, 0.8f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 1.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 0);
    glLineWidth(3.0f);
    glDrawArrays(GL_LINE_STRIP, 0, circleVertices.size() / 3);
    glLineWidth(1.0f);
    
    drawPoint(circle.center, glm::vec3(0.0f, 0.0f, 0.0f), 8.0f);
    
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void Visualization::renderSphere(const Sphere& sphere) {
    const int latSegments = 32;
    const int lonSegments = 32;
    
    // Рисуем параллели (горизонтальные окружности)
    for (int lat = 1; lat < latSegments; ++lat) {
        float latAngle = (static_cast<float>(lat) / latSegments) * static_cast<float>(M_PI);
        
        std::vector<float> latVertices;
        for (int lon = 0; lon <= lonSegments; ++lon) {
            float lonAngle = (static_cast<float>(lon) / lonSegments) * 2.0f * static_cast<float>(M_PI);
            
            float x = sphere.radius * std::sin(latAngle) * std::cos(lonAngle);
            float y = sphere.radius * std::sin(latAngle) * std::sin(lonAngle);
            float z = sphere.radius * std::cos(latAngle);
            
            latVertices.push_back(x);
            latVertices.push_back(y);
            latVertices.push_back(z);
        }
        
        if (!latVertices.empty()) {
            unsigned int VAO, VBO;
            glGenVertexArrays(1, &VAO);
            glGenBuffers(1, &VBO);
            
            glBindVertexArray(VAO);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferData(GL_ARRAY_BUFFER, latVertices.size() * sizeof(float), latVertices.data(), GL_STATIC_DRAW);
            
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(0);
            
            glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.3f, 0.7f, 1.0f, 0.6f);
            glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 1.0f);
            glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 0);
            glLineWidth(1.5f);
            glDrawArrays(GL_LINE_STRIP, 0, latVertices.size() / 3);
            glLineWidth(1.0f);
            
            glDeleteBuffers(1, &VBO);
            glDeleteVertexArrays(1, &VAO);
        }
    }
    
    // Рисуем меридианы (вертикальные окружности)
    for (int lon = 0; lon < lonSegments; lon += 2) {
        float lonAngle = (static_cast<float>(lon) / lonSegments) * 2.0f * static_cast<float>(M_PI);
        
        std::vector<float> lonVertices;
        for (int lat = 0; lat <= latSegments; ++lat) {
            float latAngle = (static_cast<float>(lat) / latSegments) * static_cast<float>(M_PI);
            
            float x = sphere.radius * std::sin(latAngle) * std::cos(lonAngle);
            float y = sphere.radius * std::sin(latAngle) * std::sin(lonAngle);
            float z = sphere.radius * std::cos(latAngle);
            
            lonVertices.push_back(x);
            lonVertices.push_back(y);
            lonVertices.push_back(z);
        }
        
        if (!lonVertices.empty()) {
            unsigned int VAO, VBO;
            glGenVertexArrays(1, &VAO);
            glGenBuffers(1, &VBO);
            
            glBindVertexArray(VAO);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferData(GL_ARRAY_BUFFER, lonVertices.size() * sizeof(float), lonVertices.data(), GL_STATIC_DRAW);
            
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(0);
            
            glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.3f, 0.7f, 1.0f, 0.6f);
            glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 1.0f);
            glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 0);
            glLineWidth(1.5f);
            glDrawArrays(GL_LINE_STRIP, 0, lonVertices.size() / 3);
            glLineWidth(1.0f);
            
            glDeleteBuffers(1, &VBO);
            glDeleteVertexArrays(1, &VAO);
        }
    }
    
    drawPoint(sphere.center, glm::vec3(0.0f, 0.0f, 0.0f), 6.0f);
}

void Visualization::renderCosineSphere(const CosineSphere& cosineSphere) {
    glm::vec3 N = glm::normalize(cosineSphere.normal);
    glm::vec3 X, Y;
    
    if (std::abs(N.x) < 0.9f) {
        X = glm::cross(N, glm::vec3(1.0f, 0.0f, 0.0f));
    } else {
        X = glm::cross(N, glm::vec3(0.0f, 1.0f, 0.0f));
    }
    X = glm::normalize(X);
    Y = glm::normalize(glm::cross(N, X));
    
    float R = cosineSphere.radius;
    const float PI = 3.14159265f;
    
    const int latitudes = 20;
    const int longitudes = 20;
    
    // ПАРАЛЛЕЛИ - ПОЛНАЯ СФЕРА
    for (int lat = 0; lat <= latitudes; ++lat) {
        float theta = (PI * lat) / latitudes;
        float sinTheta = std::sin(theta);
        float cosTheta = std::cos(theta);
        
        std::vector<float> latVertices;
        
        for (int lon = 0; lon <= longitudes; ++lon) {
            float phi = (2.0f * PI * lon) / longitudes;
            float cosPhi = std::cos(phi);
            float sinPhi = std::sin(phi);
            
            glm::vec3 point = cosineSphere.center + R * (
                sinTheta * cosPhi * X +
                sinTheta * sinPhi * Y +
                cosTheta * N
            );
            
            latVertices.push_back(point.x);
            latVertices.push_back(point.y);
            latVertices.push_back(point.z);
        }
        
        if (!latVertices.empty()) {
            unsigned int VAO, VBO;
            glGenVertexArrays(1, &VAO);
            glGenBuffers(1, &VBO);
            
            glBindVertexArray(VAO);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferData(GL_ARRAY_BUFFER, latVertices.size() * sizeof(float), latVertices.data(), GL_STATIC_DRAW);
            
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(0);
            
            glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.7f, 0.3f, 0.3f, 0.8f);
            glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 1.0f);
            glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 0);
            glLineWidth(2.0f);
            glDrawArrays(GL_LINE_STRIP, 0, latVertices.size() / 3);
            glLineWidth(1.0f);
            
            glDeleteBuffers(1, &VBO);
            glDeleteVertexArrays(1, &VAO);
        }
    }
    
    // МЕРИДИАНЫ - ПОЛНАЯ СФЕРА
    for (int lon = 0; lon < longitudes; lon += 2) {
        float phi = (2.0f * PI * lon) / longitudes;
        float cosPhi = std::cos(phi);
        float sinPhi = std::sin(phi);
        
        std::vector<float> lonVertices;
        
        for (int lat = 0; lat <= latitudes; ++lat) {
            float theta = (PI * lat) / latitudes;
            float sinTheta = std::sin(theta);
            float cosTheta = std::cos(theta);
            
            glm::vec3 point = cosineSphere.center + R * (
                sinTheta * cosPhi * X +
                sinTheta * sinPhi * Y +
                cosTheta * N
            );
            
            lonVertices.push_back(point.x);
            lonVertices.push_back(point.y);
            lonVertices.push_back(point.z);
        }
        
        if (!lonVertices.empty()) {
            unsigned int VAO, VBO;
            glGenVertexArrays(1, &VAO);
            glGenBuffers(1, &VBO);
            
            glBindVertexArray(VAO);
            glBindBuffer(GL_ARRAY_BUFFER, VBO);
            glBufferData(GL_ARRAY_BUFFER, lonVertices.size() * sizeof(float), lonVertices.data(), GL_STATIC_DRAW);
            
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(0);
            
            glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.7f, 0.3f, 0.3f, 0.8f);
            glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 1.0f);
            glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 0);
            glLineWidth(2.0f);
            glDrawArrays(GL_LINE_STRIP, 0, lonVertices.size() / 3);
            glLineWidth(1.0f);
            
            glDeleteBuffers(1, &VBO);
            glDeleteVertexArrays(1, &VAO);
        }
    }
    
    drawPoint(cosineSphere.center, glm::vec3(0.0f, 0.0f, 0.0f), 8.0f);
}

void Visualization::drawArrow(const glm::vec3& from, const glm::vec3& to, const glm::vec3& color) {
    drawLine(from, to, color, 3.0f);
    
    glm::vec3 dir = glm::normalize(to - from);
    glm::vec3 up = glm::vec3(0.0f, 0.0f, 1.0f);
    
    if (std::abs(glm::dot(dir, up)) > 0.95f) {
        up = glm::vec3(1.0f, 0.0f, 0.0f);
    }
    
    glm::vec3 right = glm::normalize(glm::cross(dir, up));
    glm::vec3 newUp = glm::normalize(glm::cross(right, dir));
    
    float arrowSize = 0.15f;
    glm::vec3 base = to - 0.3f * dir;
    
    drawLine(to, base + arrowSize * right, color, 2.0f);
    drawLine(to, base - arrowSize * right, color, 2.0f);
    drawLine(to, base + arrowSize * newUp, color, 2.0f);
    drawLine(to, base - arrowSize * newUp, color, 2.0f);
}

void Visualization::renderPoints(const std::vector<glm::vec3>& pts) {
    if (pts.empty()) return;
    
    std::vector<float> vertices;
    for (const auto& p : pts) {
        vertices.push_back(p.x);
        vertices.push_back(p.y);
        vertices.push_back(p.z);
    }
    
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), 1.0f, 0.2f, 0.2f, 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 4.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 1);
    glDrawArrays(GL_POINTS, 0, pts.size());
    
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void Visualization::render(const ShapeGenerator& generator) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(shaderProgram);
    
    float aspectRatio = (float)width / (float)height;
    float maxCoord = generator.getMaxCoord();
    
    float baseViewHeight = std::max(30.0f, maxCoord * 2.5f);
    float viewHeight = baseViewHeight / zoom;
    float viewWidth = viewHeight * aspectRatio;
    
    glm::mat4 projection = glm::ortho(
        -viewWidth / 2.0f, viewWidth / 2.0f,
        viewHeight / 2.0f, -viewHeight / 2.0f,
        0.1f, 100.0f
    );
    
    glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0, 0, -10.0f));
    view = glm::rotate(view, glm::radians(rotationX), glm::vec3(1, 0, 0));
    view = glm::rotate(view, glm::radians(rotationY), glm::vec3(0, 1, 0));
    
    glm::mat4 model = glm::mat4(1.0f);
    
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    
    renderAxes(maxCoord);
    
    if (auto triGen = dynamic_cast<const TriangleGenerator*>(&generator)) {
        renderTriangle(triGen->getTriangle());
    } else if (auto circleGen = dynamic_cast<const CircleGenerator*>(&generator)) {
        renderCircle(circleGen->getCircle());
    } else if (auto sphereGen = dynamic_cast<const SphereGenerator*>(&generator)) {
        renderSphere(sphereGen->getSphere());
    } else if (auto cosSphereGen = dynamic_cast<const CosineSphereSamplingGenerator*>(&generator)) {
        renderCosineSphere(cosSphereGen->getCosineSphere());
        
        glm::vec3 normalEnd = cosSphereGen->getCosineSphere().center + 
                             0.6f * cosSphereGen->getCosineSphere().normal;
        drawArrow(cosSphereGen->getCosineSphere().center, normalEnd, glm::vec3(1.0f, 0.0f, 0.0f));
    }
    
    renderPoints(generator.getPoints());
    
    glfwSwapBuffers(window);
    glfwPollEvents();
}

bool Visualization::shouldClose() const {
    return glfwWindowShouldClose(window);
}

void Visualization::processInput() {
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        rotationY -= 1.5f;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        rotationY += 1.5f;
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        rotationX -= 1.5f;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        rotationX += 1.5f;
}

void Visualization::cleanup() {
    if (shaderProgram) {
        glDeleteProgram(shaderProgram);
    }
    if (window) {
        glfwDestroyWindow(window);
    }
    glfwTerminate();
}