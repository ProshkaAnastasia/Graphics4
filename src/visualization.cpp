#include "visualization.h"
#include "triangle_generator.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <algorithm>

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
    
    window = glfwCreateWindow(width, height, "Triangle Sampling - Нажимайте стрелки для вращения", nullptr, nullptr);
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

void Visualization::renderAxes() {
    glm::mat4 model = glm::mat4(1.0f);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    
    // X-ось (красная) - толстая 5.0
    drawLine(glm::vec3(-4, 0, 0), glm::vec3(4, 0, 0), glm::vec3(1, 0, 0), 5.0f);
    drawLine(glm::vec3(4, 0, 0), glm::vec3(3.7f, 0.2f, 0), glm::vec3(1, 0, 0), 5.0f);
    drawLine(glm::vec3(4, 0, 0), glm::vec3(3.7f, -0.2f, 0), glm::vec3(1, 0, 0), 5.0f);
    drawLine(glm::vec3(4, 0, 0), glm::vec3(3.7f, 0, 0.2f), glm::vec3(1, 0, 0), 5.0f);
    drawLine(glm::vec3(4, 0, 0), glm::vec3(3.7f, 0, -0.2f), glm::vec3(1, 0, 0), 5.0f);
    drawText(glm::vec3(4.5f, 0.3f, 0), "X", glm::vec3(1, 0, 0));
    
    // Y-ось (зелёная) - толстая 5.0
    drawLine(glm::vec3(0, -4, 0), glm::vec3(0, 4, 0), glm::vec3(0, 1, 0), 5.0f);
    drawLine(glm::vec3(0, 4, 0), glm::vec3(0.2f, 3.7f, 0), glm::vec3(0, 1, 0), 5.0f);
    drawLine(glm::vec3(0, 4, 0), glm::vec3(-0.2f, 3.7f, 0), glm::vec3(0, 1, 0), 5.0f);
    drawLine(glm::vec3(0, 4, 0), glm::vec3(0, 3.7f, 0.2f), glm::vec3(0, 1, 0), 5.0f);
    drawLine(glm::vec3(0, 4, 0), glm::vec3(0, 3.7f, -0.2f), glm::vec3(0, 1, 0), 5.0f);
    drawText(glm::vec3(0.3f, 4.5f, 0), "Y", glm::vec3(0, 1, 0));
    
    // Z-ось (синяя) - толстая 5.0
    drawLine(glm::vec3(0, 0, -4), glm::vec3(0, 0, 4), glm::vec3(0, 0, 1), 5.0f);
    drawLine(glm::vec3(0, 0, 4), glm::vec3(0.2f, 0, 3.7f), glm::vec3(0, 0, 1), 5.0f);
    drawLine(glm::vec3(0, 0, 4), glm::vec3(-0.2f, 0, 3.7f), glm::vec3(0, 0, 1), 5.0f);
    drawLine(glm::vec3(0, 0, 4), glm::vec3(0, 0.2f, 3.7f), glm::vec3(0, 0, 1), 5.0f);
    drawLine(glm::vec3(0, 0, 4), glm::vec3(0, -0.2f, 3.7f), glm::vec3(0, 0, 1), 5.0f);
    drawText(glm::vec3(0, 0.3f, 4.5f), "Z", glm::vec3(0, 0, 1));
    
    // Начало координат (чёрная точка)
    drawPoint(glm::vec3(0, 0, 0), glm::vec3(0.2f, 0.2f, 0.2f), 8.0f);
    
    // Отметки масштаба на X (красные)
    for (int i = -4; i <= 4; i++) {
        if (i != 0) {
            drawLine(glm::vec3(i, -0.15f, 0), glm::vec3(i, 0.15f, 0), glm::vec3(1, 0.7f, 0.7f), 3.0f);
            drawLine(glm::vec3(i, 0, -0.15f), glm::vec3(i, 0, 0.15f), glm::vec3(1, 0.7f, 0.7f), 3.0f);
        }
    }
    
    // Отметки масштаба на Y (зелёные)
    for (int i = -4; i <= 4; i++) {
        if (i != 0) {
            drawLine(glm::vec3(-0.15f, i, 0), glm::vec3(0.15f, i, 0), glm::vec3(0.7f, 1, 0.7f), 3.0f);
            drawLine(glm::vec3(0, i, -0.15f), glm::vec3(0, i, 0.15f), glm::vec3(0.7f, 1, 0.7f), 3.0f);
        }
    }
    
    // Отметки масштаба на Z (синие)
    for (int i = -4; i <= 4; i++) {
        if (i != 0) {
            drawLine(glm::vec3(-0.15f, 0, i), glm::vec3(0.15f, 0, i), glm::vec3(0.7f, 0.7f, 1), 3.0f);
            drawLine(glm::vec3(0, -0.15f, i), glm::vec3(0, 0.15f, i), glm::vec3(0.7f, 0.7f, 1), 3.0f);
        }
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
    
    // Рисуем линии треугольника (светло-синий) - толстые 3.0
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.2f, 0.7f, 1.0f, 0.8f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 1.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 0);
    glLineWidth(3.0f);
    glDrawArrays(GL_LINE_LOOP, 0, 3);
    glLineWidth(1.0f);
    
    // Рисуем вершины (чёрные точки)
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), 0.0f, 0.0f, 0.0f, 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 8.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 1);
    glDrawArrays(GL_POINTS, 0, 3);
    
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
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
    
    // Красные точки
    glUniform4f(glGetUniformLocation(shaderProgram, "color"), 1.0f, 0.2f, 0.2f, 1.0f);
    glUniform1f(glGetUniformLocation(shaderProgram, "pointSize"), 4.0f);
    glUniform1i(glGetUniformLocation(shaderProgram, "isPoint"), 1);
    glDrawArrays(GL_POINTS, 0, pts.size());
    
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
}

void Visualization::render(const TriangleGenerator& generator) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glUseProgram(shaderProgram);
    
    float aspectRatio = (float)width / (float)height;
    
    // Вычисляем область видимости на основе координат треугольника
    float maxCoord = 0.0f;
    const Triangle& tri = generator.getTriangle();
    maxCoord = std::max({maxCoord, 
                         std::abs(tri.p1.x), std::abs(tri.p1.y), std::abs(tri.p1.z),
                         std::abs(tri.p2.x), std::abs(tri.p2.y), std::abs(tri.p2.z),
                         std::abs(tri.p3.x), std::abs(tri.p3.y), std::abs(tri.p3.z)});
    
    // Добавляем запас 20% для комфортного просмотра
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
    
    renderAxes();
    renderTriangle(generator.getTriangle());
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