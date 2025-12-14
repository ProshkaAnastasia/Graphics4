#pragma once

#include <vector>
#include <string>
#include <glm/glm.hpp>

struct GLFWwindow;
class TriangleGenerator;
struct Triangle; // Forward declaration

class Visualization {
public:
    Visualization();
    ~Visualization();

    bool init(int width, int height);
    void render(const TriangleGenerator& generator);
    bool shouldClose() const;
    void processInput();

    // Public variables for callbacks
    int width, height;
    float rotationX = 0;
    float rotationY = 0;
    float zoom = 1.0f;

    GLFWwindow* window = nullptr;
    unsigned int shaderProgram = 0;

    void setupShaders();
    unsigned int compileShader(const char* source, int type);
    
    // 👇 ВОТ ЗДЕСЬ БЫЛА ОШИБКА:
    // Мы добавили thickness = 1.0f, чтобы совпадало с новым кодом
    void drawLine(glm::vec3 from, glm::vec3 to, glm::vec3 color, float thickness = 1.0f);
    
    // 👇 Эту функцию мы тоже добавили в cpp, её нужно объявить
    void drawText(glm::vec3 pos, const std::string& text, glm::vec3 color);
    
    void drawPoint(glm::vec3 pos, glm::vec3 color, float size);
    
    void renderAxes();
    void renderTriangle(const Triangle& tri);
    void renderPoints(const std::vector<glm::vec3>& pts);
    void cleanup();
};
