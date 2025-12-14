#include "sphere_generator.h"
#include <random>
#include <iomanip>
#include <iostream>
#include <cmath>
#include <algorithm>

SphereGenerator::SphereGenerator() : maxCoord(0.0f), isInitialized(false) {
    generateSphere();
}

void SphereGenerator::generateSphere() {
    // Создаем только один раз
    if (isInitialized) {
        return;
    }
    
    sphere.center = glm::vec3(0.0f, 0.0f, 0.0f);
    sphere.radius = 1.0f;  // Единичная сфера
    
    maxCoord = glm::length(sphere.center) + sphere.radius;
    
    isInitialized = true;
    
    std::cout << "Единичная сфера создана:" << std::endl;
    std::cout << "  Центр: (" << sphere.center.x << ", " << sphere.center.y << ", " << sphere.center.z << ")" << std::endl;
    std::cout << "  Радиус: " << sphere.radius << std::endl;
}

bool SphereGenerator::isPointOnSphere(const glm::vec3& point) const {
    float distance = glm::length(point - sphere.center);
    const float EPSILON = 1e-4f;
    return std::abs(distance - sphere.radius) < EPSILON;
}

void SphereGenerator::generatePointsOnSphere(int count) {
    points.clear();
    points.reserve(count);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    // Равномерное распределение на единичной сфере используя:
    // Метод Фишера-Йейтса (Fisher-Yates) через сферические координаты
    // с коррекцией для равномерности
    
    for (int i = 0; i < count; ++i) {
        // Два случайных числа из [0,1)
        float u = dis(gen);  // Для азимутального угла φ
        float v = dis(gen);  // Для полярного угла θ
        
        // Азимутальный угол φ ~ U(0, 2π)
        float phi = 2.0f * static_cast<float>(M_PI) * u;
        
        // Полярный угол θ с коррекцией: θ = arccos(2v - 1)
        // Это гарантирует равномерное распределение по ПЛОЩАДИ сферы
        // без "скопления" у полюсов
        float theta = std::acos(2.0f * v - 1.0f);
        
        // Конвертируем сферические координаты в декартовы
        float sinTheta = std::sin(theta);
        
        float x = sinTheta * std::cos(phi);
        float y = sinTheta * std::sin(phi);
        float z = std::cos(theta);
        
        // Масштабируем на радиус и добавляем центр
        glm::vec3 point = sphere.center + sphere.radius * glm::vec3(x, y, z);
        points.push_back(point);
    }
    
    std::cout << "Сгенерировано " << points.size() << " направлений на единичной сфере" << std::endl;
    
    // Проверка: все ли точки лежат на сфере?
    int pointsOnSphere = 0;
    for (const auto& p : points) {
        if (isPointOnSphere(p)) {
            pointsOnSphere++;
        }
    }
    std::cout << "✓ Точек на сфере: " << pointsOnSphere << "/" << count << std::endl;
    
    // Вычисляем статистику для проверки равномерности
    // Разделяем сферу на 6 полусфер и подсчитываем точки в каждой
    int north = 0, south = 0;    // z > 0 и z < 0
    int east = 0, west = 0;      // x > 0 и x < 0
    int front = 0, back = 0;     // y > 0 и y < 0
    
    for (const auto& p : points) {
        if (p.z > 0) north++; else south++;
        if (p.x > 0) east++; else west++;
        if (p.y > 0) front++; else back++;
    }
    
    std::cout << "\n📊 Статистика распределения:" << std::endl;
    std::cout << "  Z-ось:   North=" << north << " (↑" << std::fixed << std::setprecision(1) 
              << (100.0 * north / count) << "%) | South=" << south << " (↓" 
              << (100.0 * south / count) << "%)" << std::endl;
    std::cout << "  X-ось:   East=" << east << " (→" << (100.0 * east / count) 
              << "%) | West=" << west << " (←" << (100.0 * west / count) << "%)" << std::endl;
    std::cout << "  Y-ось:   Front=" << front << " (↗" << (100.0 * front / count) 
              << "%) | Back=" << back << " (↙" << (100.0 * back / count) << "%)" << std::endl;
    
    // Ожидаемое ~50% в каждой полусфере для идеального равномерного распределения
    float tolerance = 2.0f;  // Допуск ±2% от 50%
    if (std::abs((100.0 * north / count) - 50.0) < tolerance &&
        std::abs((100.0 * east / count) - 50.0) < tolerance &&
        std::abs((100.0 * front / count) - 50.0) < tolerance) {
        std::cout << "✅ Распределение РАВНОМЕРНОЕ (все полусферы в пределах допуска)" << std::endl;
    } else {
        std::cout << "⚠️  Распределение может быть не равномерным" << std::endl;
    }
}

void SphereGenerator::generate(int pointCount) {
    generateSphere();
    generatePointsOnSphere(pointCount);
}