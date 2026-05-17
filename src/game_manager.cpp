#include "../include/game_manager.h"
#include "../include/console_utils.h"
#include <iostream>
#include <sstream>

UTF8ContentManager::UTF8ContentManager(const std::string& folder, const std::string& templates) 
    : contentFolder(folder), templatesFolder(templates), creator(folder, templates) {
    refresh();
}

void UTF8ContentManager::setTemplatesPath(const std::string& path) {
    templatesFolder = path;
    creator.setTemplatesPath(path);
}

void UTF8ContentManager::refresh() {
    sources.clear();
    
    try {
        if (!UTF8Path::exists(contentFolder)) {
            UTF8Path::create_directories(contentFolder);
            return;
        }
        
        std::vector<std::string> dirs = UTF8Path::list_directories(contentFolder);
        for (const auto& dir : dirs) {
            std::string projectPath = UTF8Path::combine(contentFolder, dir);
            std::string metaFile = UTF8Path::combine(projectPath, "story.meta");
            
            if (UTF8Path::exists(metaFile)) {
                auto source = std::make_unique<UTF8MultiFileContentSource>(projectPath);
                sources.push_back(std::move(source));
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка при сканировании: " << e.what() << std::endl;
    }
}

size_t UTF8ContentManager::getSourceCount() const {
    return sources.size();
}

void UTF8ContentManager::listSources() {
    if (sources.empty()) {
        writeWrappedLn("Нет доступных историй");
        return;
    }
    
    writeWrappedLn("ДОСТУПНЫЕ ИСТОРИИ:");
    for (size_t i = 0; i < sources.size(); ++i) {
        std::ostringstream buffer;
        buffer << (i + 1) << ". " << sources[i]->getSourceName();
        writeWrappedLn(buffer.str());
    }
}

ContentSource* UTF8ContentManager::getSource(int index) {
    if (index >= 0 && index < static_cast<int>(sources.size())) {
        return sources[index].get();
    }
    return nullptr;
}

void UTF8ContentManager::createNewProject() {
    writeWrappedLn("=== СОЗДАНИЕ НОВОГО ПРОЕКТА ===");
    
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    
    writeToConsole("Введите имя папки для проекта: ");
    std::string folderName = read_input_winapi();
    
    if (folderName.empty()) {
        writeWrappedLn("Имя папки не может быть пустым!");
        writeWrappedLn("Нажмите Enter для продолжения...");
        FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
        read_input_winapi();
        return;
    }
    
    if (!is_valid_folder_name(folderName)) {
        writeWrappedLn("Имя папки содержит недопустимые символы!");
        writeWrappedLn("Нажмите Enter для продолжения...");
        FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
        read_input_winapi();
        return;
    }
    
    writeToConsole("Введите название проекта (Enter - использовать имя папки): ");
    std::string projectTitle = read_input_winapi();
    
    creator.createStoryProject(folderName, projectTitle);
    refresh();
    
    writeWrappedLn("Проект успешно создан!");
    writeWrappedLn("Нажмите Enter для возврата в меню...");
    
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    read_input_winapi();
}

void UTF8ContentManager::listProjects() {
    writeWrappedLn("=== ПРОЕКТЫ ===");
    creator.listProjects();
    writeWrappedLn("Нажмите Enter для продолжения...");
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    read_input_winapi();
}

void UTF8ContentManager::validateProject(int index) {
    if (index < 0 || index >= static_cast<int>(sources.size())) {
        writeWrappedLn("Неверный индекс проекта!");
        return;
    }
    
    auto* source = sources[index].get();
    UTF8MultiFileContentSource* multiSource = dynamic_cast<UTF8MultiFileContentSource*>(source);
    
    if (!multiSource) {
        writeWrappedLn("Не удалось выполнить проверку синтаксиса!");
        return;
    }
    
    writeWrappedLn("=== ПРОВЕРКА СИНТАКСИСА ПРОЕКТА ===");
    std::ostringstream buffer;
    buffer << "Проект: " << source->getSourceName();
    writeWrappedLn(buffer.str());
    writeToConsoleLn("");
    
    auto errors = multiSource->validateSyntax();
    multiSource->printAllErrors();
    
    writeWrappedLn("Нажмите Enter для продолжения...");
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    read_input_winapi();
}

void UTF8ContentManager::fixWarnings(int index) {
    if (index < 0 || index >= static_cast<int>(sources.size())) {
        writeWrappedLn("Неверный индекс проекта!");
        return;
    }
    
    auto* source = sources[index].get();
    UTF8MultiFileContentSource* multiSource = dynamic_cast<UTF8MultiFileContentSource*>(source);
    
    if (!multiSource) {
        writeWrappedLn("Не удалось выполнить исправление!");
        return;
    }
    
    writeWrappedLn("=== ИСПРАВЛЕНИЕ ПРЕДУПРЕЖДЕНИЙ ===");
    std::ostringstream buffer;
    buffer << "Проект: " << source->getSourceName();
    writeWrappedLn(buffer.str());
    writeToConsoleLn("");
    
    if (multiSource->fixWarnings()) {
        writeWrappedLn("[OK] Предупреждения исправлены!");
    } else {
        writeWrappedLn("[X] Нет предупреждений для исправления.");
    }
    
    writeWrappedLn("Нажмите Enter для продолжения...");
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    read_input_winapi();
}