#include "../include/content_creator.h"
#include "../include/console_utils.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <filesystem>

namespace fs = std::filesystem;

UTF8MultiFileContentCreator::UTF8MultiFileContentCreator(const std::string& path, const std::string& templates_path) 
    : basePath(path), templatesPath(templates_path) {
    UTF8Path::create_directories(basePath);
}

void UTF8MultiFileContentCreator::setTemplatesPath(const std::string& path) {
    templatesPath = path;
}

std::string UTF8MultiFileContentCreator::loadTemplate(const std::string& templateName) {
    std::string fullPath = UTF8Path::combine(templatesPath, templateName);
    std::wstring wfullPath = utf8_to_utf16(fullPath);
    
    std::ifstream file(wfullPath.c_str(), std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Предупреждение: Не удалось загрузить шаблон " << templateName << std::endl;
        std::cerr << "Используются встроенные значения по умолчанию." << std::endl;
        return "";
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    return buffer.str();
}

std::string UTF8MultiFileContentCreator::replaceVariables(const std::string& template_content, 
                                                          const std::map<std::string, std::string>& variables) {
    std::string result = template_content;
    
    for (const auto& [key, value] : variables) {
        std::string placeholder = "{{" + key + "}}";
        size_t pos = 0;
        while ((pos = result.find(placeholder, pos)) != std::string::npos) {
            result.replace(pos, placeholder.length(), value);
            pos += value.length();
        }
    }
    
    return result;
}

void UTF8MultiFileContentCreator::createFile(const std::string& filename, const std::string& content) {
    std::wstring wfilename = utf8_to_utf16(filename);
    std::ofstream file(wfilename.c_str(), std::ios::binary);
    if (file.is_open()) {
        file << content;
        file.close();
    } else {
        std::cerr << "Ошибка создания файла: " << filename << std::endl;
    }
}

void UTF8MultiFileContentCreator::createStoryProject(const std::string& folderName, const std::string& projectTitle) {
    try {
        if (folderName.empty()) {
            std::cerr << "Имя папки не может быть пустым!" << std::endl;
            return;
        }
        
        if (!is_valid_folder_name(folderName)) {
            std::cerr << "Имя папки содержит недопустимые символы!" << std::endl;
            return;
        }
        
        std::string projectPath = UTF8Path::combine(basePath, folderName);
        
        if (UTF8Path::exists(projectPath)) {
            std::cerr << "Папка с таким именем уже существует!" << std::endl;
            return;
        }
        
        UTF8Path::create_directories(projectPath);
        
        std::string title = projectTitle.empty() ? folderName : projectTitle;
        std::string mainStoryFile = "начала.story";
        
        // Загрузка шаблонов
        std::string metaTemplate = loadTemplate("story.meta.template");
        std::string storyTemplate = loadTemplate("story_file.template");
        std::string resultsTemplate = loadTemplate("results.txt.template");
        
        // Создание story.meta
        if (!metaTemplate.empty()) {
            std::map<std::string, std::string> metaVars = {
                {"TITLE", title},
                {"AUTHOR", "Автор"},
                {"DESCRIPTION", "Описание вашей истории"},
                {"MAIN_STORY_FILE", mainStoryFile}
            };
            std::string metaContent = replaceVariables(metaTemplate, metaVars);
            createFile(UTF8Path::combine(projectPath, "story.meta"), metaContent);
        } else {
            // Встроенный запасной вариант
            std::string metaContent = 
                "# Метаданные многофайловой истории\n"
                "# Формат: ключ = значение\n"
                "# Можно использовать русские ключи\n\n"
                "название = " + title + "\n"
                "автор = Автор\n"
                "версия = 1.0\n"
                "описание = Описание вашей истории\n\n"
                "# Настройки отображения\n"
                "показывать_очки = да\n"
                "показывать_получение = да\n"
                "показывать_итог = да\n\n"
                "# Список файлов сюжета\n"
                "файл = " + mainStoryFile + " | Основная сюжетная линия\n";
            createFile(UTF8Path::combine(projectPath, "story.meta"), metaContent);
        }
        
        // Создание основного story-файла
        if (!storyTemplate.empty()) {
            createFile(UTF8Path::combine(projectPath, mainStoryFile), storyTemplate);
        } else {
            // Встроенный запасной вариант (сокращенный пример)
            std::string mainStoryContent = 
                "# Основной сюжетный файл\n\n"
                "[1]\n"
                "Вы находитесь на перекрестке трех дорог. Куда пойти?\n"
                "> Пойти по лесной тропе : 2 +5,1,0\n"
                "> Пойти по горной дороге : 3 +1,5,2\n"
                "> Вернуться домой : 0 +0,0,0\n";
            createFile(UTF8Path::combine(projectPath, mainStoryFile), mainStoryContent);
        }
        
        // Создание results.txt
        if (!resultsTemplate.empty()) {
            createFile(UTF8Path::combine(projectPath, "results.txt"), resultsTemplate);
        } else {
            // Встроенный запасной вариант
            std::string resultsContent = 
                "# ИНТЕРПРЕТАЦИЯ РЕЗУЛЬТАТОВ\n"
                "размерность = 3\n"
                "имена = Смелость, Мудрость, Удача\n\n"
                "[default]\n"
                "Спасибо за игру!\n";
            createFile(UTF8Path::combine(projectPath, "results.txt"), resultsContent);
        }
        
        std::cout << "Проект успешно создан!" << std::endl;
        std::cout << "Папка: " << folderName << std::endl;
        std::cout << "Название: " << title << std::endl;
        std::cout << "Шаблоны загружены из: " << templatesPath << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Ошибка при создании проекта: " << e.what() << std::endl;
    } catch (...) {
        std::cerr << "Неизвестная ошибка при создании проекта!" << std::endl;
    }
}

void UTF8MultiFileContentCreator::listProjects() {
    try {
        std::vector<std::string> dirs = UTF8Path::list_directories(basePath);
        if (dirs.empty()) {
            std::cout << "  Нет проектов" << std::endl;
            return;
        }
        
        for (const auto& dir : dirs) {
            std::string metaFile = UTF8Path::combine(basePath, dir + "/story.meta");
            if (UTF8Path::exists(metaFile)) {
                std::cout << "  " << dir << std::endl;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
    }
}