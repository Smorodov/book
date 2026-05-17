#pragma once
#include "utf8_utils.h"
#include <string>
#include <iostream>
#include <map>

class UTF8MultiFileContentCreator {
private:
    std::string basePath;
    std::string templatesPath;
    
    // Загрузка шаблона из файла
    std::string loadTemplate(const std::string& templateName);
    
    // Замена переменных в шаблоне
    std::string replaceVariables(const std::string& template_content, 
                                 const std::map<std::string, std::string>& variables);
    
    void createFile(const std::string& filename, const std::string& content);
    
public:
    // Конструктор с указанием путей к шаблонам
    UTF8MultiFileContentCreator(const std::string& path, const std::string& templates_path = "templates");
    
    void createStoryProject(const std::string& folderName, const std::string& projectTitle);
    void listProjects();
    
    // Метод для установки пути к шаблонам
    void setTemplatesPath(const std::string& path);
};