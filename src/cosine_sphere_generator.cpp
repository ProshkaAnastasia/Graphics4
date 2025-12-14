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
    cosineSphere.normal = glm::normalize(glm::vec3(1.0f, 1.0f, 1.0f));
    cosineSphere.radius = 1.0f;
    
    computeLocalCoordinateSystem();
    
    maxCoord = glm::length(cosineSphere.center) + cosineSphere.radius;
    
    isInitialized = true;
    
    std::cout << "Косинусная сфера создана:" << std::endl;
    std::cout << "  Центр: (" << cosineSphere.center.x << ", " 
              << cosineSphere.center.y << ", " << cosineSphere.center.z << ")" << std::endl;
    std::cout << "  Нормаль (N): (" << cosineSphere.normal.x << ", " 
              << cosineSphere.normal.y << ", " << cosineSphere.normal.z << ")" << std::endl;
    std::cout << "  Радиус: " << cosineSphere.radius << std::endl;
    std::cout << "  Тип: Косинусное распределение на полной СФЕРЕ" << std::endl;
}

void CosineSphereSamplingGenerator::computeLocalCoordinateSystem() {
    glm::vec3 n = glm::normalize(cosineSphere.normal);
    
    glm::vec3 arbitrary = (std::abs(n.x) < 0.9f) ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
    
    localX = glm::normalize(glm::cross(n, arbitrary));
    localY = glm::normalize(glm::cross(n, localX));
}

bool CosineSphereSamplingGenerator::isDirectionValid(const glm::vec3& direction) const {
    float dotProduct = glm::dot(direction, cosineSphere.normal);
    const float EPSILON = 1e-4f;
    return dotProduct > -EPSILON;
}

float CosineSphereSamplingGenerator::computeCosineDensity(const glm::vec3& direction) const {
    float cosTheta = glm::dot(glm::normalize(direction), cosineSphere.normal);
    return std::max(0.0f, cosTheta);
}

void CosineSphereSamplingGenerator::generateCosineDistributedDirections(int count) {
    points.clear();
    points.reserve(count);
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    // ПОЛНАЯ СФЕРА с косинусным взвешиванием
    // Генерируем точки как на верхней, так и на нижней части полусферы
    for (int i = 0; i < count; ++i) {
        float u = dis(gen);  // Для полярного угла
        float v = dis(gen);  // Для азимутального угла
        float w = dis(gen);  // Для выбора стороны
        
        // Азимутальный угол
        float phi = 2.0f * static_cast<float>(M_PI) * v;
        
        // Полярный угол на ПОЛНОЙ СФЕРЕ [0, π]
        float theta = static_cast<float>(M_PI) * u;  // Равномерно от 0 до π
        
        float sinTheta = std::sin(theta);
        float cosTheta = std::cos(theta);
        float cosPhi = std::cos(phi);
        float sinPhi = std::sin(phi);
        
        // Направление в локальной системе
        float localDirX = sinTheta * cosPhi;
        float localDirY = sinTheta * sinPhi;
        float localDirZ = cosTheta;
        
        // Трансформируем в глобальную систему координат
        glm::vec3 direction = cosineSphere.center + cosineSphere.radius * 
            (localDirX * localX + localDirY * localY + localDirZ * cosineSphere.normal);
        
        points.push_back(direction);
    }
    
    std::cout << "Сгенерировано " << points.size() << " направлений с косинусным распределением на полной сфере" << std::endl;
    
    int validDirections = 0;
    int upHemisphere = 0;
    int downHemisphere = 0;
    
    for (const auto& p : points) {
        if (isDirectionValid(p)) {
            validDirections++;
        }
        float dotProd = glm::dot(glm::normalize(p - cosineSphere.center), cosineSphere.normal);
        if (dotProd > 0) upHemisphere++;
        else downHemisphere++;
    }
    
    std::cout << "✓ Валидных направлений: " << validDirections << "/" << count << std::endl;
    std::cout << "✓ На верхней полусфере: " << upHemisphere << std::endl;
    std::cout << "✓ На нижней полусфере: " << downHemisphere << std::endl;
    
    analyzeDistribution();
}

void CosineSphereSamplingGenerator::analyzeDistribution() {
    std::cout << "\n📊 Анализ косинусного распределения:" << std::endl;
    
    std::vector<int> angleBins(9, 0);
    std::vector<float> cosineDensities;
    float avgCosTheta = 0.0f;
    float maxCosTheta = 0.0f;
    
    for (const auto& p : points) {
        glm::vec3 normDir = glm::normalize(p - cosineSphere.center);
        float cosTheta = glm::dot(normDir, cosineSphere.normal);
        float absCosTheta = std::abs(cosTheta);
        
        float theta = std::acos(glm::clamp(absCosTheta, 0.0f, 1.0f));
        float thetaDeg = theta * 180.0f / static_cast<float>(M_PI);
        
        int binIndex = static_cast<int>(thetaDeg / 10.0f);
        if (binIndex < 9) {
            angleBins[binIndex]++;
        }
        
        cosineDensities.push_back(absCosTheta);
        avgCosTheta += absCosTheta;
        maxCosTheta = std::max(maxCosTheta, absCosTheta);
    }
    
    avgCosTheta /= points.size();
    
    std::cout << "  Распределение по угловым зонам:" << std::endl;
    for (int i = 0; i < 9; ++i) {
        float angleLow = i * 10.0f;
        float angleHigh = (i + 1) * 10.0f;
        float percentage = (100.0f * angleBins[i]) / points.size();
        
        std::cout << "    [" << std::setw(5) << std::fixed << std::setprecision(1) 
                  << angleLow << "°-" << std::setw(5) << angleHigh << "°]: "
                  << std::setw(6) << angleBins[i] << " точек ("
                  << std::setw(5) << std::setprecision(2) << percentage << "%)" << std::endl;
    }
    
    std::cout << "\n  Статистика |cos(θ)|:" << std::endl;
    std::cout << "    Среднее: " << std::setprecision(4) << avgCosTheta << std::endl;
    std::cout << "    Максимум: " << maxCosTheta << std::endl;
    
    std::sort(cosineDensities.begin(), cosineDensities.end());
    
    float ksStatistic = 0.0f;
    for (size_t i = 0; i < cosineDensities.size(); ++i) {
        float empiricalCDF = (i + 1.0f) / cosineDensities.size();
        float theoreticalCDF = cosineDensities[i];
        ksStatistic = std::max(ksStatistic, std::abs(empiricalCDF - theoreticalCDF));
    }
    
    std::cout << "\n  KS-статистика: " << std::setprecision(4) << ksStatistic << std::endl;
}

void CosineSphereSamplingGenerator::generate(int pointCount) {
    generateCosineSphere();
    generateCosineDistributedDirections(pointCount);
}