#include "circle_generator.h"
#include <random>
#include <iostream>
#include <cmath>
#include <algorithm>

CircleGenerator::CircleGenerator() : maxCoord(0.0f), isInitialized(false) {
    generateCircle();
}

void CircleGenerator::generateCircle() {
    // Создаем только один раз
    if (isInitialized) {
        return;  // ← ВЫХОД если уже инициализирован
    }
    
    circle.center = glm::vec3(0.0f, 0.0f, 0.0f);
    circle.normal = glm::vec3(0.0f, 0.0f, 1.0f);
    circle.radius = 10.0f;
    
    maxCoord = glm::length(circle.center) + circle.radius;
    maxCoord = std::max(maxCoord, circle.radius);
    
    isInitialized = true;  // ← ОТМЕЧАЕМ что инициализирована
    
    std::cout << "Круг создан:" << std::endl;
    std::cout << "  Центр: (" << circle.center.x << ", " << circle.center.y << ", " << circle.center.z << ")" << std::endl;
    std::cout << "  Нормаль: (" << circle.normal.x << ", " << circle.normal.y << ", " << circle.normal.z << ")" << std::endl;
    std::cout << "  Радиус: " << circle.radius << std::endl;
}

glm::vec3 CircleGenerator::getLocalX() const {
    glm::vec3 n = glm::normalize(circle.normal);
    glm::vec3 arbitrary = (std::abs(n.x) < 0.9f) ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    return glm::normalize(glm::cross(n, arbitrary));
}

glm::vec3 CircleGenerator::getLocalY() const {
    glm::vec3 n = glm::normalize(circle.normal);
    glm::vec3 x = getLocalX();
    return glm::normalize(glm::cross(n, x));
}

bool CircleGenerator::isPointInCircle(const glm::vec3& point) const {
    glm::vec3 toPoint = point - circle.center;
    glm::vec3 n = glm::normalize(circle.normal);
    
    float distanceToPlane = std::abs(glm::dot(toPoint, n));
    glm::vec3 projectionOnPlane = toPoint - distanceToPlane * n;
    float distanceInPlane = glm::length(projectionOnPlane);
    
    const float EPSILON = 1e-5f;
    return (distanceToPlane < EPSILON) && (distanceInPlane <= circle.radius + EPSILON);
}

void CircleGenerator::generatePointsInCircle(int count) {
    points.clear();
    points.reserve(count);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    glm::vec3 localX = getLocalX();
    glm::vec3 localY = getLocalY();
    
    for (int i = 0; i < count; ++i) {
        float randomRadius = std::sqrt(dis(gen)) * circle.radius;
        float angle = dis(gen) * 2.0f * static_cast<float>(M_PI);
        
        float x = randomRadius * std::cos(angle);
        float y = randomRadius * std::sin(angle);
        
        glm::vec3 point = circle.center + x * localX + y * localY;
        points.push_back(point);
    }
    
    std::cout << "Сгенерировано " << points.size() << " точек внутри круга" << std::endl;
}

void CircleGenerator::generate(int pointCount) {
    generateCircle();         // Генерирует только в конструкторе, здесь выход
    generatePointsInCircle(pointCount);
}