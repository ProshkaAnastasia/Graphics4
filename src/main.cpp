#include <iostream>
#include <memory>
#include "visualization.h"
#include "triangle_generator.h"
#include "circle_generator.h"

int main() {
    try {
        std::cout << "======================================" << std::endl;
        std::cout << "Shape Sampling Visualization" << std::endl;
        std::cout << "======================================" << std::endl << std::endl;
        
        Visualization viz;
        if (!viz.init(1200, 900)) {
            std::cerr << "Ошибка инициализации визуализации" << std::endl;
            return -1;
        }
        
        // === ПЕРЕКЛЮЧЕНИЕ МЕЖДУ ФИГУРАМИ ===
        // Раскомментируй нужную строку:
        
        std::unique_ptr<ShapeGenerator> generator;
        
        // ✓ ТРЕУГОЛЬНИК
        std::cout << "Генерация ТРЕУГОЛЬНИКА..." << std::endl;
        auto triGen = std::make_unique<TriangleGenerator>();
        triGen->generate(100000);
        generator = std::move(triGen);
        
        // ✗ КРУГ (раскомментируй вместо кода треугольника выше):
        /*
        std::cout << "Генерация КРУГА..." << std::endl;
        auto circleGen = std::make_unique<CircleGenerator>();
        circleGen->generate(100000);
        generator = std::move(circleGen);
        */
        
        std::cout << std::endl << "Управление:" << std::endl;
        std::cout << "  ← → ↑ ↓ - вращение" << std::endl;
        std::cout << "  Скролл - масштаб" << std::endl;
        std::cout << "  R - сброс вида" << std::endl;
        std::cout << "  ESC - выход" << std::endl << std::endl;
        
        while (!viz.shouldClose()) {
            viz.processInput();
            viz.render(*generator);
        }
        
        viz.cleanup();
        std::cout << "Программа завершена" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
        return -1;
    }
}