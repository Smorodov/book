#pragma once
#include "content_source.h"
#include "content_creator.h"
#include <vector>
#include <memory>
#include <string>

class UTF8ContentManager {
private:
    std::string contentFolder;
    std::string templatesFolder;
    std::vector<std::unique_ptr<ContentSource>> sources;
    UTF8MultiFileContentCreator creator;
    
public:
    // Конструктор с одним параметром (folder)
    UTF8ContentManager(const std::string& folder);
    
    // Конструктор с двумя параметрами
    UTF8ContentManager(const std::string& folder, const std::string& templates);
    
    void refresh();
    size_t getSourceCount() const;
    void listSources();
    ContentSource* getSource(int index);
    void createNewProject();
    void listProjects();
    void validateProject(int index);
    void fixWarnings(int index);
    
    // Метод для изменения пути к шаблонам
    void setTemplatesPath(const std::string& path);
};