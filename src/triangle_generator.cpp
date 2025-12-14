#include "triangle_generator.h"
#include <random>
#include <iostream>
#include <algorithm>

TriangleGenerator::TriangleGenerator() : maxCoord(0.0f), isInitialized(false) {
    generateTriangle();
}

void TriangleGenerator::generateTriangle() {
    // Создаем только один раз
    if (isInitialized) {
        return;  // ← ВЫХОД если уже инициализирован
    }
    
    triangle.p1 = glm::vec3(10.5f, 7.5f, 13.0f);
    triangle.p2 = glm::vec3(-10.0f, -12.5f, 0.5f);
    triangle.p3 = glm::vec3(5.5f, 15.0f, -1.5f);
    
    maxCoord = std::max({
        std::abs(triangle.p1.x), std::abs(triangle.p1.y), std::abs(triangle.p1.z),
        std::abs(triangle.p2.x), std::abs(triangle.p2.y), std::abs(triangle.p2.z),
        std::abs(triangle.p3.x), std::abs(triangle.p3.y), std::abs(triangle.p3.z)
    });
    
    isInitialized = true;  // ← ОТМЕЧАЕМ что инициализирована
    
    std::cout << "Треугольник создан:" << std::endl;
    std::cout << "  P1: (" << triangle.p1.x << ", " << triangle.p1.y << ", " << triangle.p1.z << ")" << std::endl;
    std::cout << "  P2: (" << triangle.p2.x << ", " << triangle.p2.y << ", " << triangle.p2.z << ")" << std::endl;
    std::cout << "  P3: (" << triangle.p3.x << ", " << triangle.p3.y << ", " << triangle.p3.z << ")" << std::endl;
}

void TriangleGenerator::generatePointsOnTriangle(int count) {
    points.clear();
    points.reserve(count);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    for (int i = 0; i < count; ++i) {
        float r1 = dis(gen);
        float r2 = dis(gen);
        
        if (r1 + r2 > 1.0f) {
            r1 = 1.0f - r1;
            r2 = 1.0f - r2;
        }
        
        float r3 = 1.0f - r1 - r2;
        
        glm::vec3 point = r1 * triangle.p1 + r2 * triangle.p2 + r3 * triangle.p3;
        points.push_back(point);
    }
    
    std::cout << "Сгенерировано " << points.size() << " точек на треугольнике" << std::endl;
}

void TriangleGenerator::generate(int pointCount) {
    generateTriangle();           // Генерирует только в конструкторе, здесь выход
    generatePointsOnTriangle(pointCount);
}