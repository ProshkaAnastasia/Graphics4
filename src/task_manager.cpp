#include "task_manager.h"
#include "triangle_generator.h"
#include "circle_generator.h"
#include <iostream>
#include <iomanip>

TaskManager::TaskManager() {
    // Регистрируем все доступные задачи
    
    // Задача 1: Треугольник
    registerTask("triangle", {
        "Triangle Sampling",
        "Генерирует 100000 равномерно распределённых точек внутри треугольника\n"
        "Метод: Барицентрические координаты",
        []() -> std::unique_ptr<ShapeGenerator> {
            return std::make_unique<TriangleGenerator>();
        }
    });
    
    // Задача 2: Круг
    registerTask("circle", {
        "Circle Sampling",
        "Генерирует 100000 равномерно распределённых точек внутри круга\n"
        "Метод: Полярные координаты с коррекцией r = sqrt(U)",
        []() -> std::unique_ptr<ShapeGenerator> {
            return std::make_unique<CircleGenerator>();
        }
    });
}

void TaskManager::registerTask(const std::string& id, const TaskInfo& info) {
    tasks[id] = info;
}

const std::unordered_map<std::string, TaskInfo>& TaskManager::getTasks() const {
    return tasks;
}

std::unique_ptr<ShapeGenerator> TaskManager::createGenerator(const std::string& taskId) const {
    auto it = tasks.find(taskId);
    if (it == tasks.end()) {
        throw std::runtime_error("Unknown task: " + taskId);
    }
    return it->second.factory();
}

void TaskManager::printHelp() const {
    std::cout << "\n╔════════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║            Shape Sampling - Доступные задачи                   ║" << std::endl;
    std::cout << "╚════════════════════════════════════════════════════════════════╝" << std::endl << std::endl;
    
    for (const auto& [id, info] : tasks) {
        std::cout << "📌 ID: " << std::left << std::setw(12) << ("\"" + id + "\"");
        std::cout << " | Название: " << info.name << std::endl;
        std::cout << "   Описание: " << info.description << std::endl << std::endl;
    }
}

void TaskManager::printTaskInfo(const std::string& taskId) const {
    auto it = tasks.find(taskId);
    if (it == tasks.end()) {
        std::cerr << "❌ Задача не найдена: " << taskId << std::endl;
        std::cerr << "Используй: program_name <task_id>" << std::endl;
        printHelp();
        return;
    }
    
    const auto& info = it->second;
    std::cout << "\n📋 Задача: " << info.name << std::endl;
    std::cout << "📝 Описание: " << info.description << std::endl;
}

std::vector<std::string> TaskManager::listTasks() const {
    std::vector<std::string> ids;
    for (const auto& [id, _] : tasks) {
        ids.push_back(id);
    }
    return ids;
}