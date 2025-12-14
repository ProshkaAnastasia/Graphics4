#pragma once

#include "shape_generator.h"
#include <glm/glm.hpp>

struct Circle {
    glm::vec3 center;
    glm::vec3 normal;
    float radius;
};

class CircleGenerator : public ShapeGenerator {
public:
    CircleGenerator();
    
    void generate(int pointCount = 100000) override;
    const std::vector<glm::vec3>& getPoints() const override { return points; }
    float getMaxCoord() const override { return maxCoord; }
    const char* getName() const override { return "Circle"; }
    
    const Circle& getCircle() const { return circle; }
    bool isPointInCircle(const glm::vec3& point) const;
    
private:
    Circle circle;
    std::vector<glm::vec3> points;
    float maxCoord;
    bool isInitialized = false;  // ← ФЛАГ инициализации
    
    glm::vec3 getLocalX() const;
    glm::vec3 getLocalY() const;
    
    void generateCircle();
    void generatePointsInCircle(int count);
};