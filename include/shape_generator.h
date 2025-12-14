#pragma once

#include <vector>
#include <glm/glm.hpp>

// Базовый интерфейс для всех фигур
class ShapeGenerator {
public:
    virtual ~ShapeGenerator() = default;
    
    virtual void generate(int pointCount = 100000) = 0;
    virtual const std::vector<glm::vec3>& getPoints() const = 0;
    virtual float getMaxCoord() const = 0;
    virtual const char* getName() const = 0;
};