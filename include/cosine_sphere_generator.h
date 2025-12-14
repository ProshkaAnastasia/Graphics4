#pragma once

#include "shape_generator.h"
#include <glm/glm.hpp>

struct CosineSphere {
    glm::vec3 center;      // C - центр
    glm::vec3 normal;      // N - вектор нормали (направление максимальной вероятности)
    float radius;          // R - радиус полусферы
};

class CosineSphereSamplingGenerator : public ShapeGenerator {
public:
    CosineSphereSamplingGenerator();
    
    void generate(int pointCount = 100000) override;
    const std::vector<glm::vec3>& getPoints() const override { return points; }
    float getMaxCoord() const override { return maxCoord; }
    const char* getName() const override { return "CosineSphere"; }
    
    const CosineSphere& getCosineSphere() const { return cosineSphere; }
    bool isDirectionValid(const glm::vec3& direction) const;
    
private:
    CosineSphere cosineSphere;
    std::vector<glm::vec3> points;
    float maxCoord;
    bool isInitialized = false;
    
    // Локальная система координат для полусферы
    glm::vec3 localX;
    glm::vec3 localY;
    
    void generateCosineSphere();
    void generateCosineDistributedDirections(int count);
    void computeLocalCoordinateSystem();
    
    // Вспомогательные методы для проверки распределения
    float computeCosineDensity(const glm::vec3& direction) const;
    void analyzeDistribution();
};