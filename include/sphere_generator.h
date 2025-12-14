#pragma once

#include "shape_generator.h"
#include <glm/glm.hpp>

struct Sphere {
    glm::vec3 center;      // C - центр сферы
    float radius;          // R - радиус сферы
};

class SphereGenerator : public ShapeGenerator {
public:
    SphereGenerator();
    
    void generate(int pointCount = 100000) override;
    const std::vector<glm::vec3>& getPoints() const override { return points; }
    float getMaxCoord() const override { return maxCoord; }
    const char* getName() const override { return "Sphere"; }
    
    const Sphere& getSphere() const { return sphere; }
    bool isPointOnSphere(const glm::vec3& point) const;
    
private:
    Sphere sphere;
    std::vector<glm::vec3> points;
    float maxCoord;
    bool isInitialized = false;
    
    void generateSphere();
    void generatePointsOnSphere(int count);
};