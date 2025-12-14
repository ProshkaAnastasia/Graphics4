#pragma once

#include "shape_generator.h"
#include <glm/glm.hpp>

struct Triangle {
    glm::vec3 p1, p2, p3;
};

class TriangleGenerator : public ShapeGenerator {
public:
    TriangleGenerator();
    
    void generate(int pointCount = 100000) override;
    const std::vector<glm::vec3>& getPoints() const override { return points; }
    float getMaxCoord() const override { return maxCoord; }
    const char* getName() const override { return "Triangle"; }
    
    const Triangle& getTriangle() const { return triangle; }
    
private:
    Triangle triangle;
    std::vector<glm::vec3> points;
    float maxCoord;
    bool isInitialized = false;  // ← ФЛАГ инициализации
    
    void generateTriangle();
    void generatePointsOnTriangle(int count);
};