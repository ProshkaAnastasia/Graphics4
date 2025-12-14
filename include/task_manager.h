#pragma once

#include "shape_generator.h"
#include <memory>
#include <unordered_map>
#include <functional>
#include <vector>
#include <string>

// Функция-фабрика для создания генератора
using GeneratorFactory = std::function<std::unique_ptr<ShapeGenerator>()>;

// Реестр задач с их описаниями
struct TaskInfo {
    std::string name;           // Название задачи
    std::string description;    // Описание
    GeneratorFactory factory;   // Функция для создания генератора
};

// Менеджер задач
class TaskManager {
public:
    TaskManager();
    
    // Зарегистрировать новое задание
    void registerTask(const std::string& id, const TaskInfo& info);
    
    // Получить список всех заданий
    const std::unordered_map<std::string, TaskInfo>& getTasks() const;
    
    // Создать генератор по ID задачи
    std::unique_ptr<ShapeGenerator> createGenerator(const std::string& taskId) const;
    
    // Показать помощь по всем заданиям
    void printHelp() const;
    
    // Показать информацию о конкретном задании
    void printTaskInfo(const std::string& taskId) const;
    
    // Список доступных заданий
    std::vector<std::string> listTasks() const;
    
private:
    std::unordered_map<std::string, TaskInfo> tasks;
};