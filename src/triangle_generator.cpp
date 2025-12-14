#include "triangle_generator.h"
#include <random>
#include <iostream>

TriangleGenerator::TriangleGenerator() {
    // Треугольник в 3D (не в плоскости OXY)
    triangle.p1 = glm::vec3(10.5f, 7.5f, 13.0f);
    triangle.p2 = glm::vec3(-10.0f, -12.5f, 0.5f);
    triangle.p3 = glm::vec3(5.5f, 15.0f, -1.5f);
}

void TriangleGenerator::generateTriangle() {
    // Треугольник уже инициализирован в конструкторе
    std::cout << "Треугольник создан:" << std::endl;
    std::cout << "  P1: (" << triangle.p1.x << ", " << triangle.p1.y << ", " << triangle.p1.z << ")" << std::endl;
    std::cout << "  P2: (" << triangle.p2.x << ", " << triangle.p2.y << ", " << triangle.p2.z << ")" << std::endl;
    std::cout << "  P3: (" << triangle.p3.x << ", " << triangle.p3.y << ", " << triangle.p3.z << ")" << std::endl;
}

void TriangleGenerator::generatePointsOnTriangle(int count) {
    points.clear();
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    for (int i = 0; i < count; ++i) {
        // Барицентрические координаты для равномерного распределения на треугольнике
        float r1 = dis(gen);
        float r2 = dis(gen);
        
        // Преобразуем в корректные барицентрические координаты
        if (r1 + r2 > 1.0f) {
            r1 = 1.0f - r1;
            r2 = 1.0f - r2;
        }
        
        float r3 = 1.0f - r1 - r2;
        
        // Вычисляем точку на треугольнике
        glm::vec3 point = r1 * triangle.p1 + r2 * triangle.p2 + r3 * triangle.p3;
        
        // Добавляем небольшой шум по Z (для лучшей видимости)
        point.z += (dis(gen) - 0.5f) * 0.01f;
        
        points.push_back(point);
    }
    
    std::cout << "Сгенерировано " << points.size() << " точек на треугольнике" << std::endl;
}

float TriangleGenerator::randomFloat(float min, float max) const {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(min, max);
    return dis(gen);
}
