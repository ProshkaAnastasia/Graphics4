#ifndef TRIANGLE_GENERATOR_H
#define TRIANGLE_GENERATOR_H

#include <vector>
#include <glm/glm.hpp>

struct Triangle {
    glm::vec3 p1, p2, p3;
};

class TriangleGenerator {
public:
    TriangleGenerator();
    
    void generateTriangle();
    void generatePointsOnTriangle(int count);
    
    const Triangle& getTriangle() const { return triangle; }
    const std::vector<glm::vec3>& getPoints() const { return points; }
    
private:
    Triangle triangle;
    std::vector<glm::vec3> points;
    
    float randomFloat(float min, float max) const;
};

#endif
