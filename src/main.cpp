#include <iostream>
#include <memory>
#include "visualization.h"
#include "task_manager.h"

void printUsage(const std::string& programName) {
    std::cout << "\n📖 Использование:" << std::endl;
    std::cout << "  " << programName << " <task_id> [point_count]" << std::endl;
    std::cout << "\n📌 Примеры:" << std::endl;
    std::cout << "  " << programName << " triangle         # Треугольник с 100000 точек" << std::endl;
    std::cout << "  " << programName << " circle           # Круг с 100000 точек" << std::endl;
    std::cout << "  " << programName << " triangle 50000   # Треугольник с 50000 точек" << std::endl;
    std::cout << "  " << programName << " --help           # Показать все доступные задачи" << std::endl;
    std::cout << "\n";
}

int main(int argc, char* argv[]) {
    try {
        // Создаем менеджер задач
        TaskManager taskManager;
        
        // Парсим аргументы командной строки
        std::string taskId = "triangle";  // По умолчанию
        int pointCount = 100000;
        
        if (argc > 1) {
            std::string arg = argv[1];
            
            // Показать помощь
            if (arg == "--help" || arg == "-h") {
                taskManager.printHelp();
                return 0;
            }
            
            // Показать список задач
            if (arg == "--list" || arg == "-l") {
                std::cout << "\n📝 Доступные задачи:" << std::endl;
                for (const auto& id : taskManager.listTasks()) {
                    std::cout << "  • " << id << std::endl;
                }
                std::cout << "\n";
                return 0;
            }
            
            taskId = arg;
        }
        
        if (argc > 2) {
            pointCount = std::stoi(argv[2]);
            if (pointCount < 1 || pointCount > 10000000) {
                std::cerr << "❌ Количество точек должно быть от 1 до 10,000,000" << std::endl;
                return 1;
            }
        }
        
        // Валидация задачи
        try {
            taskManager.createGenerator(taskId);  // Проверяем что задача существует
        } catch (const std::exception& e) {
            std::cerr << "❌ " << e.what() << std::endl;
            printUsage(argv[0]);
            taskManager.printHelp();
            return 1;
        }
        
        std::cout << "\n╔════════════════════════════════════════════════════════════════╗" << std::endl;
        std::cout << "║               Shape Sampling Visualization                     ║" << std::endl;
        std::cout << "╚════════════════════════════════════════════════════════════════╝" << std::endl;
        
        // Показываем информацию о выбранной задаче
        taskManager.printTaskInfo(taskId);
        
        // Инициализация визуализации
        std::cout << "\n🔧 Инициализация визуализации..." << std::endl;
        Visualization viz;
        if (!viz.init(1200, 900)) {
            std::cerr << "❌ Ошибка инициализации визуализации" << std::endl;
            return -1;
        }
        
        // Создаем генератор для выбранной задачи
        std::cout << "📊 Генерация " << pointCount << " точек..." << std::endl;
        auto generator = taskManager.createGenerator(taskId);
        generator->generate(pointCount);
        
        std::cout << "✅ Готово!" << std::endl << std::endl;
        
        // Управление
        std::cout << "╔════════════════════════════════════════════════════════════════╗" << std::endl;
        std::cout << "║                         Управление                             ║" << std::endl;
        std::cout << "╠════════════════════════════════════════════════════════════════╣" << std::endl;
        std::cout << "║  ← →  ↑  ↓   Вращение в 3D                                     ║" << std::endl;
        std::cout << "║  Колесо мыши  Масштабирование (зум)                            ║" << std::endl;
        std::cout << "║  R            Сброс на исходное положение                      ║" << std::endl;
        std::cout << "║  ESC          Выход                                            ║" << std::endl;
        std::cout << "╚════════════════════════════════════════════════════════════════╝" << std::endl << std::endl;
        
        // Основной loop
        while (!viz.shouldClose()) {
            viz.processInput();
            viz.render(*generator);
        }
        
        viz.cleanup();
        std::cout << "\n✅ Программа завершена" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "❌ Ошибка: " << e.what() << std::endl;
        return -1;
    }
}