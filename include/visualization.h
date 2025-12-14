#pragma once

#include <string>
#include <glm/glm.hpp>
#include <vector>

struct GLFWwindow;
class ShapeGenerator;
class TriangleGenerator;
class CircleGenerator;
struct Triangle;
struct Circle;
struct Sphere;
struct CosineSphere;

class Visualization {
public:
    Visualization();
    ~Visualization();

    bool init(int width, int height);
    void render(const ShapeGenerator& generator);
    bool shouldClose() const;
    void processInput();
    void cleanup();

    // Public variables for callbacks
    int width, height;
    float rotationX = 0;
    float rotationY = 0;
    float zoom = 1.0f;

    GLFWwindow* window = nullptr;
    unsigned int shaderProgram = 0;

private:
    void setupShaders();
    unsigned int compileShader(const char* source, int type);
    
    void drawLine(glm::vec3 from, glm::vec3 to, glm::vec3 color, float thickness = 1.0f);
    void drawPoint(glm::vec3 pos, glm::vec3 color, float size);
    void drawText(glm::vec3 pos, const std::string& text, glm::vec3 color);
    
    void renderAxes(float maxCoord);
    void renderTriangle(const Triangle& tri);
    void renderCircle(const Circle& circle);
    void renderPoints(const std::vector<glm::vec3>& pts);
    void renderSphere(const Sphere& sphere);
    void renderCosineSphere(const CosineSphere& cosineSphere);
    void drawArrow(const glm::vec3& from, const glm::vec3& to, const glm::vec3& color);
};