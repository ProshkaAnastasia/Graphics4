#include <iostream>
#include "triangle_generator.h"
#include "visualization.h"

int main() {
    try {
        std::cout << "Генерация треугольника и точек..." << std::endl;
        
        TriangleGenerator generator;
        generator.generateTriangle();
        generator.generatePointsOnTriangle(100000);
        
        std::cout << "Инициализация визуализации..." << std::endl;
        
        Visualization viz;
        if (!viz.init(1200, 800)) {
            std::cerr << "Ошибка инициализации визуализации" << std::endl;
            return -1;
        }
        
        std::cout << "Управление:" << std::endl;
        std::cout << "  Стрелки ← → ↑ ↓ - вращение" << std::endl;
        std::cout << "  Скролл - зум" << std::endl;
        std::cout << "  R - сброс" << std::endl;
        std::cout << "  ESC - выход" << std::endl;
        
        while (!viz.shouldClose()) {
            viz.processInput();
            viz.render(generator);
        }
        
        viz.cleanup();
        std::cout << "Программа завершена" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
        return -1;
    }
}
