#include "cosine_sphere_generator.h"
#include <random>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <numeric>

CosineSphereSamplingGenerator::CosineSphereSamplingGenerator() 
    : maxCoord(0.0f), isInitialized(false) {
    generateCosineSphere();
}

void CosineSphereSamplingGenerator::generateCosineSphere() {
    if (isInitialized) {
        return;
    }
    
    cosineSphere.center = glm::vec3(0.0f, 0.0f, 0.0f);
    cosineSphere.normal = glm::normalize(glm::vec3(1.0f, 1.0f, 1.0f));  // Произвольное направление
    cosineSphere.radius = 1.0f;  // Единичная полусфера
    
    computeLocalCoordinateSystem();
    
    maxCoord = glm::length(cosineSphere.center) + cosineSphere.radius;
    
    isInitialized = true;
    
    std::cout << "Косинусная полусфера создана:" << std::endl;
    std::cout << "  Центр: (" << cosineSphere.center.x << ", " 
              << cosineSphere.center.y << ", " << cosineSphere.center.z << ")" << std::endl;
    std::cout << "  Нормаль (N): (" << cosineSphere.normal.x << ", " 
              << cosineSphere.normal.y << ", " << cosineSphere.normal.z << ")" << std::endl;
    std::cout << "  Радиус: " << cosineSphere.radius << std::endl;
    std::cout << "  Тип: Косинусное распределение ρ(θ) ∝ cos(θ)" << std::endl;
}

void CosineSphereSamplingGenerator::computeLocalCoordinateSystem() {
    glm::vec3 n = glm::normalize(cosineSphere.normal);
    
    // Выбираем произвольный вектор, не параллельный n
    glm::vec3 arbitrary = (std::abs(n.x) < 0.9f) ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    
    // Вычисляем локальные оси X и Y
    localX = glm::normalize(glm::cross(n, arbitrary));
    localY = glm::normalize(glm::cross(n, localX));
}

bool CosineSphereSamplingGenerator::isDirectionValid(const glm::vec3& direction) const {
    // Направление должно находиться в полусфере, определяемой нормалью
    float dotProduct = glm::dot(direction, cosineSphere.normal);
    
    // Для корректных направлений косинусное распределение скалярное произведение должно быть ≥ 0
    const float EPSILON = 1e-4f;
    return dotProduct > -EPSILON;
}

float CosineSphereSamplingGenerator::computeCosineDensity(const glm::vec3& direction) const {
    // p(ω) ∝ cos(θ) где θ - угол между направлением и нормалью
    float cosTheta = glm::dot(glm::normalize(direction), cosineSphere.normal);
    return std::max(0.0f, cosTheta);  // cos(θ) для θ ∈ [0, π/2]
}

void CosineSphereSamplingGenerator::generateCosineDistributedDirections(int count) {
    points.clear();
    points.reserve(count);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    // Косинусное распределение на полусфере методом инверсии
    // Интеграл от cos(θ)dθ даёт нам нужное распределение
    //
    // Для косинусного распределения:
    // PDF(θ) = cos(θ)  для θ ∈ [0, π/2]
    // CDF(θ) = sin(θ)
    // Инверсия: θ = arcsin(u)  или более удобно: θ = arccos(sqrt(1-u))
    //
    // Для азимутального угла φ как обычно: φ ~ U(0, 2π)
    
    for (int i = 0; i < count; ++i) {
        float u = dis(gen);  // Для полярного угла
        float v = dis(gen);  // Для азимутального угла
        
        // Азимутальный угол
        float phi = 2.0f * static_cast<float>(M_PI) * v;
        
        // Полярный угол с косинусным взвешиванием
        // θ = arccos(sqrt(u))  это даёт распределение ρ(θ) ∝ cos(θ)
        float theta = std::acos(std::sqrt(u));
        
        // Конвертируем в декартовы координаты в локальной системе
        float sinTheta = std::sin(theta);
        float localDirX = sinTheta * std::cos(phi);
        float localDirY = sinTheta * std::sin(phi);
        float localDirZ = std::cos(theta);  // = sqrt(u)
        
        // Трансформируем в глобальную систему координат
        glm::vec3 direction = cosineSphere.center + cosineSphere.radius * 
            (localDirX * localX + localDirY * localY + localDirZ * cosineSphere.normal);
        
        points.push_back(direction);
    }
    
    std::cout << "Сгенерировано " << points.size() << " направлений с косинусным распределением" << std::endl;
    
    // Проверка: все ли направления в верхней полусфере?
    int validDirections = 0;
    for (const auto& p : points) {
        if (isDirectionValid(p)) {
            validDirections++;
        }
    }
    std::cout << "✓ Валидных направлений: " << validDirections << "/" << count << std::endl;
    
    analyzeDistribution();
}

void CosineSphereSamplingGenerator::analyzeDistribution() {
    std::cout << "\n📊 Анализ косинусного распределения:" << std::endl;
    
    // Разделяем полусферу на угловые зоны и анализируем плотность
    std::vector<int> angleBins(9, 0);  // 9 бинов для углов 0-90 градусов (10 градусов каждый)
    
    std::vector<float> cosineDensities;
    float avgCosTheta = 0.0f;
    float maxCosTheta = 0.0f;
    
    for (const auto& p : points) {
        glm::vec3 normDir = glm::normalize(p - cosineSphere.center);
        float cosTheta = glm::dot(normDir, cosineSphere.normal);
        
        if (cosTheta >= 0) {  // Только верхняя полусфера
            float theta = std::acos(cosTheta);
            float thetaDeg = theta * 180.0f / static_cast<float>(M_PI);
            
            int binIndex = static_cast<int>(thetaDeg / 10.0f);
            if (binIndex < 9) {
                angleBins[binIndex]++;
            }
            
            cosineDensities.push_back(cosTheta);
            avgCosTheta += cosTheta;
            maxCosTheta = std::max(maxCosTheta, cosTheta);
        }
    }
    
    avgCosTheta /= points.size();
    
    // Вывод распределения по угловым зонам
    std::cout << "  Распределение по угловым зонам:" << std::endl;
    for (int i = 0; i < 9; ++i) {
        float angleLow = i * 10.0f;
        float angleHigh = (i + 1) * 10.0f;
        float percentage = (100.0f * angleBins[i]) / points.size();
        
        // Ожидаемое количество для косинусного распределения
        float expectedLow = std::sin(angleLow * static_cast<float>(M_PI) / 180.0f);
        float expectedHigh = std::sin(angleHigh * static_cast<float>(M_PI) / 180.0f);
        float expectedPercentage = 100.0f * (expectedHigh - expectedLow);
        
        std::cout << "    [" << std::setw(5) << std::fixed << std::setprecision(1) 
                  << angleLow << "°-" << std::setw(5) << angleHigh << "°]: "
                  << std::setw(6) << angleBins[i] << " точек ("
                  << std::setw(5) << std::setprecision(2) << percentage << "%) | "
                  << "Ожидаемо: " << std::setw(5) << std::setprecision(2) << expectedPercentage << "%" << std::endl;
    }
    
    // Статистика cos(θ)
    std::cout << "\n  Статистика cos(θ):" << std::endl;
    std::cout << "    Среднее: " << std::setprecision(4) << avgCosTheta << std::endl;
    std::cout << "    Максимум: " << maxCosTheta << std::endl;
    
    // Проверка Колмогорова-Смирнова (упрощённо)
    // Для косинусного распределения: CDF(θ) = sin(θ)
    std::sort(cosineDensities.begin(), cosineDensities.end());
    
    float ksStatistic = 0.0f;
    for (size_t i = 0; i < cosineDensities.size(); ++i) {
        float empiricalCDF = (i + 1.0f) / cosineDensities.size();
        float theoreticalCDF = cosineDensities[i];  // CDF(θ) = sin(θ) = cos_theta
        ksStatistic = std::max(ksStatistic, std::abs(empiricalCDF - theoreticalCDF));
    }
    
    std::cout << "\n  KS-статистика: " << std::setprecision(4) << ksStatistic << std::endl;
    if (ksStatistic < 0.02f) {
        std::cout << "  ✅ Распределение СООТВЕТСТВУЕТ косинусному закону (KS < 0.02)" << std::endl;
    } else {
        std::cout << "  ⚠️  Отклонение от косинусного распределения (KS = " << ksStatistic << ")" << std::endl;
    }
}

void CosineSphereSamplingGenerator::generate(int pointCount) {
    generateCosineSphere();
    generateCosineDistributedDirections(pointCount);
}