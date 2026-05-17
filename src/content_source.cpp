#include <functional>
#include "../include/content_source.h"
#include "../include/utf8_utils.h"
#include "../include/console_utils.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <cctype>
#include <set>
#include <queue>

UTF8MultiFileContentSource::UTF8MultiFileContentSource(const std::string& path) : storyPath(path) {
    metadataFile = UTF8Path::combine(path, "story.meta");
    if (UTF8Path::exists(metadataFile)) {
        metadata = loadMetadata(metadataFile);
    }
}

std::string UTF8MultiFileContentSource::getFileNameWithoutExt(const std::string& filename) {
    size_t dot_pos = filename.find_last_of('.');
    if (dot_pos != std::string::npos) {
        return filename.substr(0, dot_pos);
    }
    return filename;
}

std::pair<std::string, int> UTF8MultiFileContentSource::parseReference(const std::string& reference, const std::string& currentFile) {
    if (reference == "0") {
        return {"", 0};
    }
    
    size_t at_pos = reference.find('@');
    
    if (at_pos != std::string::npos) {
        std::string file_ref = reference.substr(0, at_pos);
        std::string id_str = reference.substr(at_pos + 1);
        
        file_ref.erase(0, file_ref.find_first_not_of(" \t"));
        file_ref.erase(file_ref.find_last_not_of(" \t") + 1);
        
        std::string target_file = resolveFileReference(file_ref);
        
        try {
            int target_id = std::stoi(id_str);
            return {target_file, target_id};
        } catch (...) {
            return {"", 0};
        }
    } else {
        try {
            int target_id = std::stoi(reference);
            return {currentFile, target_id};
        } catch (...) {
            return {"", 0};
        }
    }
}

std::string UTF8MultiFileContentSource::resolveFileReference(const std::string& reference) {
    if (reference.find('.') != std::string::npos) {
        return reference;
    }
    
    auto it = fileExtensions.find(reference);
    if (it != fileExtensions.end()) {
        return it->second;
    }
    
    return reference + ".story";
}

std::vector<std::string> UTF8MultiFileContentSource::splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string line;
    
    for (size_t i = 0; i < text.length(); ++i) {
        char c = text[i];
        if (c == '\n') {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            lines.push_back(line);
            line.clear();
        } else if (c != '\r') {
            line += c;
        }
    }
    
    if (!line.empty()) {
        if (line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }
    
    return lines;
}

std::string UTF8MultiFileContentSource::removeBOM(const std::string& content, const std::string& filename) {
    if (content.size() >= 3 && 
        (unsigned char)content[0] == 0xEF && 
        (unsigned char)content[1] == 0xBB && 
        (unsigned char)content[2] == 0xBF) {
        
        SyntaxError error;
        error.type = SyntaxError::WARNING_BOM_DETECTED;
        error.file = filename;
        error.line = 1;
        error.column = 0;
        error.message = "Файл содержит BOM. Рекомендуется сохранять файлы без BOM.";
        error.context = "Начало файла: EF BB BF";
        syntaxErrors.push_back(error);
        
        return content.substr(3);
    }
    return content;
}

std::string UTF8MultiFileContentSource::readFile(const std::string& filename) {
    std::wstring wfilename = utf8_to_utf16(filename);
    std::ifstream file(wfilename.c_str(), std::ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    std::string content;
    file.seekg(0, std::ios::end);
    content.resize(file.tellg());
    file.seekg(0, std::ios::beg);
    file.read(&content[0], content.size());
    file.close();
    
    content = removeBOM(content, filename);
    
    content.erase(std::remove(content.begin(), content.end(), '\v'), content.end());
    
    return content;
}

bool UTF8MultiFileContentSource::saveFileWithoutBOM(const std::string& filename, const std::string& content) {
    try {
        std::string backupFile = filename + ".bak";
        
        std::wstring wfilename = utf8_to_utf16(filename);
        std::wstring wbackupFile = utf8_to_utf16(backupFile);
        
        if (UTF8Path::exists(filename)) {
            std::ifstream src(wfilename.c_str(), std::ios::binary);
            std::ofstream dst(wbackupFile.c_str(), std::ios::binary);
            if (src.is_open() && dst.is_open()) {
                dst << src.rdbuf();
                dst.close();
                src.close();
            }
        }
        
        std::ofstream file(wfilename.c_str(), std::ios::binary | std::ios::trunc);
        if (!file.is_open()) {
            return false;
        }
        
        file << content;
        file.close();
        
        if (UTF8Path::exists(backupFile)) {
            fs::remove(utf8_to_utf16(backupFile));
        }
        
        return true;
    } catch (...) {
        return false;
    }
}

std::vector<int> UTF8MultiFileContentSource::parseScoreVector(const std::string& scoreStr, int lineNum, 
                                       const std::string& filename, const std::string& context) {
    std::vector<int> result;
    std::stringstream ss(scoreStr);
    std::string item;
    
    while (std::getline(ss, item, ',')) {
        item.erase(0, item.find_first_not_of(" \t"));
        item.erase(item.find_last_not_of(" \t") + 1);
        try {
            if (item.empty()) {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_SCORE_VECTOR;
                error.file = filename;
                error.line = lineNum;
                error.column = 0;
                error.message = "Пустое значение в векторе очков";
                error.context = context;
                syntaxErrors.push_back(error);
                result.push_back(0);
            } else {
                result.push_back(std::stoi(item));
            }
        } catch (...) {
            SyntaxError error;
            error.type = SyntaxError::ERROR_INVALID_SCORE_VECTOR;
            error.file = filename;
            error.line = lineNum;
            error.column = 0;
            error.message = "Невозможно преобразовать '" + item + "' в число";
            error.context = context;
            syntaxErrors.push_back(error);
            result.push_back(0);
        }
    }
    
    return result;
}

std::map<std::pair<std::string, int>, StoryNode> UTF8MultiFileContentSource::parseStoryFile(const std::string& filename, 
                                                                      const std::string& fileContent) {
    std::map<std::pair<std::string, int>, StoryNode> nodes;
    std::vector<std::string> lines = splitLines(fileContent);
    
    StoryNode currentNode;
    bool readingNode = false;
    bool readingText = false;
    int lineNum = 0;
    int nodeStartLine = 0;
    
    for (const auto& rawLine : lines) {
        lineNum++;
        std::string line = rawLine;
        
        if (line.empty()) continue;
        
        if (line[0] == '#') {
            if (readingNode && readingText) {
                if (!currentNode.text.empty()) {
                    currentNode.text += "\n";
                }
                currentNode.text += line;
            }
            continue;
        }
        
        if (line[0] == '[') {
            if (readingNode && currentNode.id != 0) {
                if (currentNode.text.empty()) {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_EMPTY_NODE;
                    error.file = filename;
                    error.line = nodeStartLine;
                    error.column = 0;
                    error.message = "Узел " + std::to_string(currentNode.id) + " не содержит текста";
                    error.context = "Узел начинается со строки " + std::to_string(nodeStartLine);
                    syntaxErrors.push_back(error);
                }
                currentNode.sourceFile = filename;
                currentNode.lineNumber = nodeStartLine;
                nodes[{filename, currentNode.id}] = currentNode;
            }
            
            currentNode = StoryNode();
            size_t bracket_end = line.find(']');
            if (bracket_end != std::string::npos) {
                try {
                    std::string idStr = line.substr(1, bracket_end - 1);
                    idStr.erase(0, idStr.find_first_not_of(" \t"));
                    idStr.erase(idStr.find_last_not_of(" \t") + 1);
                    
                    if (!idStr.empty()) {
                        bool validId = true;
                        for (char c : idStr) {
                            if (!isdigit(c)) {
                                validId = false;
                                break;
                            }
                        }
                        
                        if (validId) {
                            currentNode.id = std::stoi(idStr);
                            readingNode = true;
                            readingText = true;
                            currentNode.text = "";
                            currentNode.sourceFile = filename;
                            nodeStartLine = lineNum;
                        } else {
                            SyntaxError error;
                            error.type = SyntaxError::ERROR_INVALID_ID;
                            error.file = filename;
                            error.line = lineNum;
                            error.column = 0;
                            error.message = "ID узла должен содержать только цифры";
                            error.context = line;
                            syntaxErrors.push_back(error);
                            readingNode = false;
                        }
                    } else {
                        SyntaxError error;
                        error.type = SyntaxError::ERROR_INVALID_ID;
                        error.file = filename;
                        error.line = lineNum;
                        error.column = 0;
                        error.message = "Пустой ID узла";
                        error.context = line;
                        syntaxErrors.push_back(error);
                        readingNode = false;
                    }
                } catch (const std::exception& e) {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_ID;
                    error.file = filename;
                    error.line = lineNum;
                    error.column = 0;
                    error.message = std::string("Неверный формат ID: ") + e.what();
                    error.context = line;
                    syntaxErrors.push_back(error);
                    readingNode = false;
                }
            } else {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_ID;
                error.file = filename;
                error.line = lineNum;
                error.column = 0;
                error.message = "Незакрытая скобка '['";
                error.context = line;
                syntaxErrors.push_back(error);
                readingNode = false;
            }
        }
        else if (readingNode && !line.empty() && line[0] == '>') {
            readingText = false;
            
            size_t colon_pos = line.find(':');
            if (colon_pos != std::string::npos) {
                std::string choice_text = line.substr(1, colon_pos - 1);
                std::string rest = line.substr(colon_pos + 1);
                
                choice_text.erase(0, choice_text.find_first_not_of(" \t"));
                choice_text.erase(choice_text.find_last_not_of(" \t") + 1);
                
                if (choice_text.empty()) {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_CHOICE_FORMAT;
                    error.file = filename;
                    error.line = lineNum;
                    error.column = 0;
                    error.message = "Текст выбора не может быть пустым";
                    error.context = line;
                    syntaxErrors.push_back(error);
                }
                
                rest.erase(0, rest.find_first_not_of(" \t"));
                
                size_t plus_pos = rest.find('+');
                std::string reference;
                std::vector<int> scoreVector;
                
                if (plus_pos != std::string::npos) {
                    reference = rest.substr(0, plus_pos);
                    std::string scoreStr = rest.substr(plus_pos + 1);
                    
                    reference.erase(0, reference.find_first_not_of(" \t"));
                    reference.erase(reference.find_last_not_of(" \t") + 1);
                    
                    scoreVector = parseScoreVector(scoreStr, lineNum, filename, line);
                    
                    if (dimension.size > 0 && !scoreVector.empty()) {
                        if (scoreVector.size() != (size_t)dimension.size) {
                            SyntaxError error;
                            error.type = SyntaxError::ERROR_SCORE_DIMENSION_MISMATCH;
                            error.file = filename;
                            error.line = lineNum;
                            error.column = 0;
                            error.message = "Неверная размерность вектора очков. Ожидалось " + 
                                            std::to_string(dimension.size) + ", получено " + 
                                            std::to_string(scoreVector.size());
                            error.context = line;
                            syntaxErrors.push_back(error);
                        }
                    }
                } else {
                    reference = rest;
                    reference.erase(0, reference.find_first_not_of(" \t"));
                    reference.erase(reference.find_last_not_of(" \t") + 1);
                }
                
                if (reference != "0") {
                    size_t at_pos = reference.find('@');
                    if (at_pos != std::string::npos) {
                        std::string file_ref = reference.substr(0, at_pos);
                        std::string id_str = reference.substr(at_pos + 1);
                        
                        file_ref.erase(0, file_ref.find_first_not_of(" \t"));
                        file_ref.erase(file_ref.find_last_not_of(" \t") + 1);
                        id_str.erase(0, id_str.find_first_not_of(" \t"));
                        id_str.erase(id_str.find_last_not_of(" \t") + 1);
                        
                        if (file_ref.empty()) {
                            SyntaxError error;
                            error.type = SyntaxError::ERROR_INVALID_REFERENCE;
                            error.file = filename;
                            error.line = lineNum;
                            error.column = 0;
                            error.message = "Пустое имя файла в ссылке";
                            error.context = line;
                            syntaxErrors.push_back(error);
                        }
                        
                        bool validId = true;
                        for (char c : id_str) {
                            if (!isdigit(c)) {
                                validId = false;
                                break;
                            }
                        }
                        
                        if (!validId || id_str.empty()) {
                            SyntaxError error;
                            error.type = SyntaxError::ERROR_INVALID_REFERENCE;
                            error.file = filename;
                            error.line = lineNum;
                            error.column = 0;
                            error.message = "ID узла должен быть числом";
                            error.context = line;
                            syntaxErrors.push_back(error);
                        }
                    } else {
                        bool validId = true;
                        for (char c : reference) {
                            if (!isdigit(c)) {
                                validId = false;
                                break;
                            }
                        }
                        
                        if (!validId) {
                            SyntaxError error;
                            error.type = SyntaxError::ERROR_INVALID_REFERENCE;
                            error.file = filename;
                            error.line = lineNum;
                            error.column = 0;
                            error.message = "Ссылка должна быть числом или форматом 'файл@число'";
                            error.context = line;
                            syntaxErrors.push_back(error);
                        }
                    }
                }
                
                int choice_id = currentNode.choices.size() + 1;
                currentNode.choices.push_back({0, choice_text, reference});
                
                if (!scoreVector.empty()) {
                    currentNode.scores[choice_id] = scoreVector;
                }
            } else {
                SyntaxError error;
                error.type = SyntaxError::ERROR_MISSING_COLON;
                error.file = filename;
                error.line = lineNum;
                error.column = 0;
                error.message = "В строке выбора отсутствует двоеточие ':'";
                error.context = line;
                syntaxErrors.push_back(error);
            }
        }
        else if (readingNode && readingText) {
            if (!currentNode.text.empty()) {
                currentNode.text += "\n";
            }
            currentNode.text += line;
        }
    }
    
    if (readingNode && currentNode.id != 0) {
        if (currentNode.text.empty()) {
            SyntaxError error;
            error.type = SyntaxError::ERROR_EMPTY_NODE;
            error.file = filename;
            error.line = nodeStartLine;
            error.column = 0;
            error.message = "Узел " + std::to_string(currentNode.id) + " не содержит текста";
            error.context = "Узел начинается со строки " + std::to_string(nodeStartLine);
            syntaxErrors.push_back(error);
        }
        if (currentNode.choices.empty()) {
            SyntaxError error;
            error.type = SyntaxError::ERROR_NO_CHOICES;
            error.file = filename;
            error.line = nodeStartLine;
            error.column = 0;
            error.message = "Узел " + std::to_string(currentNode.id) + " не содержит выборов";
            error.context = "Узел начинается со строки " + std::to_string(nodeStartLine);
            syntaxErrors.push_back(error);
        }
        currentNode.sourceFile = filename;
        currentNode.lineNumber = nodeStartLine;
        nodes[{filename, currentNode.id}] = currentNode;
    }
    
    return nodes;
}

bool UTF8MultiFileContentSource::evaluateCondition(const std::string& condition, const std::vector<int>& scores) {
    if (condition == "default") return true;
    
    std::string cond = condition;
    
    for (size_t i = 0; i < dimension.names.size(); i++) {
        std::string name = dimension.names[i];
        size_t pos = 0;
        while ((pos = cond.find(name, pos)) != std::string::npos) {
            bool valid = true;
            if (pos > 0 && (isalnum(cond[pos-1]) || cond[pos-1] == '_')) valid = false;
            if (pos + name.length() < cond.length() && (isalnum(cond[pos + name.length()]) || cond[pos + name.length()] == '_')) valid = false;
            
            if (valid) {
                std::string value = std::to_string(scores[i]);
                cond.replace(pos, name.length(), value);
                pos += value.length();
            } else {
                pos += 1;
            }
        }
    }
    
    size_t sum_pos = cond.find("Сумма");
    if (sum_pos != std::string::npos) {
        int total = 0;
        for (int score : scores) total += score;
        cond.replace(sum_pos, 5, std::to_string(total));
    }
    
    cond.erase(remove_if(cond.begin(), cond.end(), ::isspace), cond.end());
    
    try {
        if (cond.find('>') != std::string::npos) {
            size_t op_pos = cond.find('>');
            std::string left = cond.substr(0, op_pos);
            std::string right = cond.substr(op_pos + 1);
            
            double leftVal = std::stod(left);
            double rightVal = std::stod(right);
            return leftVal > rightVal;
        }
        else if (cond.find('<') != std::string::npos) {
            size_t op_pos = cond.find('<');
            std::string left = cond.substr(0, op_pos);
            std::string right = cond.substr(op_pos + 1);
            
            double leftVal = std::stod(left);
            double rightVal = std::stod(right);
            return leftVal < rightVal;
        }
        else if (cond.find('=') != std::string::npos) {
            size_t op_pos = cond.find('=');
            std::string left = cond.substr(0, op_pos);
            std::string right = cond.substr(op_pos + 1);
            
            size_t dash_pos = right.find('-');
            if (dash_pos != std::string::npos) {
                std::string minStr = right.substr(0, dash_pos);
                std::string maxStr = right.substr(dash_pos + 1);
                
                double leftVal = std::stod(left);
                double minVal = std::stod(minStr);
                double maxVal = std::stod(maxStr);
                return leftVal >= minVal && leftVal <= maxVal;
            } else {
                double leftVal = std::stod(left);
                double rightVal = std::stod(right);
                return leftVal == rightVal;
            }
        }
    } catch (const std::exception& e) {
        return false;
    }
    
    return false;
}

std::vector<ResultInterpretation> UTF8MultiFileContentSource::parseResultsFile(const std::string& filename, 
                                                         const std::string& fileContent) {
    std::vector<ResultInterpretation> fileResults;
    std::vector<std::string> lines = splitLines(fileContent);
    int lineNum = 0;
    
    static const std::map<std::string, std::string> russianKeys = {
        {"размерность", "dim"},
        {"имена", "names"}
    };
    
    for (const auto& line : lines) {
        lineNum++;
        for (const auto& [rusKey, engKey] : russianKeys) {
            std::string searchStr = rusKey + " =";
            if (line.find(searchStr) != std::string::npos) {
                size_t eq_pos = line.find('=');
                if (eq_pos != std::string::npos) {
                    std::string value = line.substr(eq_pos + 1);
                    value.erase(0, value.find_first_not_of(" \t"));
                    value.erase(value.find_last_not_of(" \t") + 1);
                    
                    if (engKey == "dim") {
                        try {
                            dimension.size = std::stoi(value);
                        } catch (...) {
                            SyntaxError error;
                            error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                            error.file = filename;
                            error.line = lineNum;
                            error.column = 0;
                            error.message = "Размерность должна быть числом";
                            error.context = line;
                            syntaxErrors.push_back(error);
                        }
                    } else if (engKey == "names") {
                        std::stringstream ss(value);
                        std::string name;
                        while (std::getline(ss, name, ',')) {
                            name.erase(0, name.find_first_not_of(" \t"));
                            name.erase(name.find_last_not_of(" \t") + 1);
                            if (!name.empty()) {
                                dimension.names.push_back(name);
                            } else {
                                SyntaxError error;
                                error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                                error.file = filename;
                                error.line = lineNum;
                                error.column = 0;
                                error.message = "Пустое имя компоненты";
                                error.context = line;
                                syntaxErrors.push_back(error);
                            }
                        }
                    }
                }
                break;
            }
        }
    }
    
    if (dimension.size > 0 && dimension.names.size() != (size_t)dimension.size) {
        SyntaxError error;
        error.type = SyntaxError::ERROR_SCORE_DIMENSION_MISMATCH;
        error.file = filename;
        error.line = 1;
        error.column = 0;
        error.message = "Количество имен (" + std::to_string(dimension.names.size()) + 
                       ") не соответствует размерности (" + std::to_string(dimension.size) + ")";
        syntaxErrors.push_back(error);
    }
    
    ResultInterpretation currentResult;
    bool readingDesc = false;
    bool isDefault = false;
    lineNum = 0;
    
    for (const auto& rawLine : lines) {
        lineNum++;
        std::string line = rawLine;
        if (line.empty()) continue;
        
        if (line[0] == '#') continue;
        
        if (line[0] == '[') {
            if (readingDesc) {
                currentResult.sourceFile = filename;
                currentResult.lineNumber = lineNum;
                currentResult.isDefault = isDefault;
                fileResults.push_back(currentResult);
            }
            
            currentResult = ResultInterpretation();
            size_t bracket_end = line.find(']');
            if (bracket_end != std::string::npos) {
                std::string condition = line.substr(1, bracket_end - 1);
                condition.erase(0, condition.find_first_not_of(" \t"));
                condition.erase(condition.find_last_not_of(" \t") + 1);
                
                if (condition == "default") {
                    isDefault = true;
                    currentResult.condition = "default";
                } else {
                    isDefault = false;
                    currentResult.condition = condition;
                    
                    std::string tempCond = condition;
                    for (size_t i = 0; i < dimension.names.size(); i++) {
                        size_t pos = 0;
                        while ((pos = tempCond.find(dimension.names[i], pos)) != std::string::npos) {
                            tempCond.replace(pos, dimension.names[i].length(), "0");
                        }
                    }
                    tempCond.erase(remove_if(tempCond.begin(), tempCond.end(), ::isspace), tempCond.end());
                    
                    if (tempCond.find('>') == std::string::npos && 
                        tempCond.find('<') == std::string::npos && 
                        tempCond.find('=') == std::string::npos) {
                        SyntaxError error;
                        error.type = SyntaxError::ERROR_INVALID_CONDITION;
                        error.file = filename;
                        error.line = lineNum;
                        error.column = 0;
                        error.message = "Условие должно содержать оператор сравнения (>, <, =)";
                        error.context = line;
                        syntaxErrors.push_back(error);
                    }
                }
            } else {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_CONDITION;
                error.file = filename;
                error.line = lineNum;
                error.column = 0;
                error.message = "Незакрытая скобка '[' в условии";
                error.context = line;
                syntaxErrors.push_back(error);
            }
            
            readingDesc = true;
            currentResult.description = "";
        }
        else if (readingDesc) {
            if (!currentResult.description.empty()) {
                currentResult.description += "\n";
            }
            currentResult.description += line;
        }
    }
    
    if (readingDesc) {
        currentResult.sourceFile = filename;
        currentResult.lineNumber = lineNum;
        currentResult.isDefault = isDefault;
        fileResults.push_back(currentResult);
    }
    
    return fileResults;
}

StoryMetadata UTF8MultiFileContentSource::loadMetadata(const std::string& filename) {
    StoryMetadata meta;
    
    std::string content = readFile(filename);
    if (content.empty()) {
        return meta;
    }
    
    std::vector<std::string> lines = splitLines(content);
    int lineNum = 0;
    
    static const std::map<std::string, std::function<void(StoryMetadata&, const std::string&, int)>> russianHandlers = {
        {"название", [this](StoryMetadata& m, const std::string& v, int l) { 
            if (v.empty()) {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                error.file = metadataFile;
                error.line = l;
                error.column = 0;
                error.message = "Название не может быть пустым";
                syntaxErrors.push_back(error);
            }
            m.title = v; 
        }},
        {"автор", [this](StoryMetadata& m, const std::string& v, int l) { 
            if (v.empty()) {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                error.file = metadataFile;
                error.line = l;
                error.column = 0;
                error.message = "Автор не может быть пустым";
                syntaxErrors.push_back(error);
            }
            m.author = v; 
        }},
        {"версия", [](StoryMetadata& m, const std::string& v, int) { m.version = v; }},
        {"описание", [](StoryMetadata& m, const std::string& v, int) { m.description = v; }},
        {"показывать_очки", [this](StoryMetadata& m, const std::string& v, int l) { 
            std::string lower = v;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            if (lower == "да" || lower == "true" || lower == "1") {
                m.showScores = true;
            } else if (lower == "нет" || lower == "false" || lower == "0") {
                m.showScores = false;
            } else {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                error.file = metadataFile;
                error.line = l;
                error.column = 0;
                error.message = "Значение должно быть 'да'/'нет', 'true'/'false' или '1'/'0'";
                error.context = v;
                syntaxErrors.push_back(error);
            }
        }},
        {"показывать_получение", [this](StoryMetadata& m, const std::string& v, int l) { 
            std::string lower = v;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            if (lower == "да" || lower == "true" || lower == "1") {
                m.showGain = true;
            } else if (lower == "нет" || lower == "false" || lower == "0") {
                m.showGain = false;
            } else {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                error.file = metadataFile;
                error.line = l;
                error.column = 0;
                error.message = "Значение должно быть 'да'/'нет', 'true'/'false' или '1'/'0'";
                error.context = v;
                syntaxErrors.push_back(error);
            }
        }},
        {"показывать_итог", [this](StoryMetadata& m, const std::string& v, int l) { 
            std::string lower = v;
            std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
            if (lower == "да" || lower == "true" || lower == "1") {
                m.showFinal = true;
            } else if (lower == "нет" || lower == "false" || lower == "0") {
                m.showFinal = false;
            } else {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                error.file = metadataFile;
                error.line = l;
                error.column = 0;
                error.message = "Значение должно быть 'да'/'нет', 'true'/'false' или '1'/'0'";
                error.context = v;
                syntaxErrors.push_back(error);
            }
        }},
        {"файл", [this](StoryMetadata& m, const std::string& v, int l) { 
            size_t pipe_pos = v.find('|');
            std::string filename;
            std::string desc;
            
            if (pipe_pos != std::string::npos) {
                filename = v.substr(0, pipe_pos);
                desc = v.substr(pipe_pos + 1);
                
                filename.erase(0, filename.find_first_not_of(" \t"));
                filename.erase(filename.find_last_not_of(" \t") + 1);
                desc.erase(0, desc.find_first_not_of(" \t"));
                desc.erase(desc.find_last_not_of(" \t") + 1);
            } else {
                filename = v;
                filename.erase(0, filename.find_first_not_of(" \t"));
                filename.erase(filename.find_last_not_of(" \t") + 1);
                desc = "Основной файл";
            }
            
            if (filename.empty()) {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_FILE_REFERENCE;
                error.file = metadataFile;
                error.line = l;
                error.column = 0;
                error.message = "Имя файла не может быть пустым";
                syntaxErrors.push_back(error);
            } else {
                std::string ext = UTF8Path::get_extension(filename);
                if (ext != ".story" && ext != ".txt" && ext != ".res") {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_FILE_REFERENCE;
                    error.file = metadataFile;
                    error.line = l;
                    error.column = 0;
                    error.message = "Файл должен иметь расширение .story, .txt или .res";
                    error.context = filename;
                    syntaxErrors.push_back(error);
                }
                
                m.files.push_back(filename);
                m.fileDescriptions[filename] = desc;
                
                std::string nameWithoutExt = getFileNameWithoutExt(filename);
                fileExtensions[nameWithoutExt] = filename;
            }
        }}
    };
    
    for (const auto& line : lines) {
        lineNum++;
        if (line.empty() || line[0] == '#') continue;
        
        size_t eq_pos = line.find('=');
        if (eq_pos != std::string::npos) {
            std::string key = line.substr(0, eq_pos);
            std::string value = line.substr(eq_pos + 1);
            
            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            value.erase(0, value.find_first_not_of(" \t"));
            
            size_t comment_pos = value.find('#');
            if (comment_pos != std::string::npos) {
                value = value.substr(0, comment_pos);
            }
            
            value.erase(value.find_last_not_of(" \t") + 1);
            
            auto it = russianHandlers.find(key);
            if (it != russianHandlers.end()) {
                it->second(meta, value, lineNum);
            }
            else if (key == "title") {
                if (value.empty()) {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                    error.file = metadataFile;
                    error.line = lineNum;
                    error.column = 0;
                    error.message = "Название не может быть пустым";
                    syntaxErrors.push_back(error);
                }
                meta.title = value;
            }
            else if (key == "author") {
                if (value.empty()) {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                    error.file = metadataFile;
                    error.line = lineNum;
                    error.column = 0;
                    error.message = "Автор не может быть пустым";
                    syntaxErrors.push_back(error);
                }
                meta.author = value;
            }
            else if (key == "version") meta.version = value;
            else if (key == "description") meta.description = value;
            else if (key == "show_scores") {
                std::string lowerValue = value;
                std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);
                if (lowerValue == "true" || lowerValue == "1") {
                    meta.showScores = true;
                } else if (lowerValue == "false" || lowerValue == "0") {
                    meta.showScores = false;
                } else {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                    error.file = metadataFile;
                    error.line = lineNum;
                    error.column = 0;
                    error.message = "Значение должно быть 'true'/'false' или '1'/'0'";
                    error.context = value;
                    syntaxErrors.push_back(error);
                }
            }
            else if (key == "show_gain") {
                std::string lowerValue = value;
                std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);
                if (lowerValue == "true" || lowerValue == "1") {
                    meta.showGain = true;
                } else if (lowerValue == "false" || lowerValue == "0") {
                    meta.showGain = false;
                } else {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                    error.file = metadataFile;
                    error.line = lineNum;
                    error.column = 0;
                    error.message = "Значение должно быть 'true'/'false' или '1'/'0'";
                    error.context = value;
                    syntaxErrors.push_back(error);
                }
            }
            else if (key == "show_final") {
                std::string lowerValue = value;
                std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);
                if (lowerValue == "true" || lowerValue == "1") {
                    meta.showFinal = true;
                } else if (lowerValue == "false" || lowerValue == "0") {
                    meta.showFinal = false;
                } else {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_METADATA_VALUE;
                    error.file = metadataFile;
                    error.line = lineNum;
                    error.column = 0;
                    error.message = "Значение должно быть 'true'/'false' или '1'/'0'";
                    error.context = value;
                    syntaxErrors.push_back(error);
                }
            }
            else if (key == "file") {
                size_t pipe_pos = value.find('|');
                std::string filename;
                std::string desc;
                
                if (pipe_pos != std::string::npos) {
                    filename = value.substr(0, pipe_pos);
                    desc = value.substr(pipe_pos + 1);
                    
                    filename.erase(0, filename.find_first_not_of(" \t"));
                    filename.erase(filename.find_last_not_of(" \t") + 1);
                    desc.erase(0, desc.find_first_not_of(" \t"));
                    desc.erase(desc.find_last_not_of(" \t") + 1);
                } else {
                    filename = value;
                    filename.erase(0, filename.find_first_not_of(" \t"));
                    filename.erase(filename.find_last_not_of(" \t") + 1);
                    desc = "Основной файл";
                }
                
                if (filename.empty()) {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_FILE_REFERENCE;
                    error.file = metadataFile;
                    error.line = lineNum;
                    error.column = 0;
                    error.message = "Имя файла не может быть пустым";
                    syntaxErrors.push_back(error);
                } else {
                    std::string ext = UTF8Path::get_extension(filename);
                    if (ext != ".story" && ext != ".txt" && ext != ".res") {
                        SyntaxError error;
                        error.type = SyntaxError::ERROR_INVALID_FILE_REFERENCE;
                        error.file = metadataFile;
                        error.line = lineNum;
                        error.column = 0;
                        error.message = "Файл должен иметь расширение .story, .txt или .res";
                        error.context = filename;
                        syntaxErrors.push_back(error);
                    }
                    
                    meta.files.push_back(filename);
                    meta.fileDescriptions[filename] = desc;
                    
                    std::string nameWithoutExt = getFileNameWithoutExt(filename);
                    fileExtensions[nameWithoutExt] = filename;
                }
            } else {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_METADATA_KEY;
                error.file = metadataFile;
                error.line = lineNum;
                error.column = 0;
                error.message = "Неизвестный ключ метаданных";
                error.context = key;
                syntaxErrors.push_back(error);
            }
        } else {
            if (!line.empty() && line[0] != '#') {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_METADATA_KEY;
                error.file = metadataFile;
                error.line = lineNum;
                error.column = 0;
                error.message = "Строка должна содержать знак '='";
                error.context = line;
                syntaxErrors.push_back(error);
            }
        }
    }
    
    return meta;
}

std::map<int, StoryNode> UTF8MultiFileContentSource::loadStory() {
    storyNodes.clear();
    storyNodesByFile.clear();
    processedFiles.clear();
    
    for (const auto& file : metadata.files) {
        std::string fullPath = UTF8Path::combine(storyPath, file);
        if (UTF8Path::exists(fullPath)) {
            if (processedFiles.find(file) == processedFiles.end()) {
                std::string content = readFile(fullPath);
                if (!content.empty()) {
                    auto fileNodes = parseStoryFile(file, content);
                    
                    for (const auto& [key, node] : fileNodes) {
                        storyNodesByFile[key] = node;
                    }
                }
                
                processedFiles.insert(file);
            }
        } else {
            SyntaxError error;
            error.type = SyntaxError::ERROR_INVALID_FILE_REFERENCE;
            error.file = metadataFile;
            error.line = 0;
            error.column = 0;
            error.message = "Указанный файл не существует: " + file;
            syntaxErrors.push_back(error);
        }
    }
    
    std::map<std::string, std::set<int>> fileNodes;
    for (const auto& [key, node] : storyNodesByFile) {
        fileNodes[key.first].insert(key.second);
        
        bool idUnique = true;
        for (const auto& [otherFile, ids] : fileNodes) {
            if (otherFile != key.first && ids.find(key.second) != ids.end()) {
                idUnique = false;
                
                SyntaxError error;
                error.type = SyntaxError::ERROR_DUPLICATE_ID;
                error.file = node.sourceFile;
                error.line = node.lineNumber;
                error.column = 0;
                error.message = "ID " + std::to_string(key.second) + 
                               " уже используется в файле " + otherFile;
                syntaxErrors.push_back(error);
                
                break;
            }
        }
        
        if (idUnique) {
            storyNodes[key.second] = node;
        }
    }
    
    return storyNodes;
}

std::vector<ResultInterpretation> UTF8MultiFileContentSource::loadResults() {
    results.clear();
    dimension = ScoreDimension();
    
    std::string resultsPath = UTF8Path::combine(storyPath, "results.txt");
    if (UTF8Path::exists(resultsPath)) {
        std::string content = readFile(resultsPath);
        if (!content.empty()) {
            results = parseResultsFile("results.txt", content);
        }
    }
    
    try {
        std::vector<std::string> files = UTF8Path::list_directory(storyPath);
        for (const auto& file : files) {
            if (UTF8Path::get_extension(file) == ".res") {
                std::string fullPath = UTF8Path::combine(storyPath, file);
                std::string content = readFile(fullPath);
                auto fileResults = parseResultsFile(file, content);
                results.insert(results.end(), fileResults.begin(), fileResults.end());
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка при загрузке результатов: " << e.what() << std::endl;
    }
    
    validateResultConditions();
    
    return results;
}

bool UTF8MultiFileContentSource::validateResultConditions() {
    bool valid = true;
    
    for (const auto& result : results) {
        if (result.isDefault) continue;
        
        std::string cond = result.condition;
        for (size_t i = 0; i < dimension.names.size(); i++) {
            size_t pos = 0;
            while ((pos = cond.find(dimension.names[i], pos)) != std::string::npos) {
                bool validName = true;
                if (pos > 0 && (isalnum(cond[pos-1]) || cond[pos-1] == '_')) validName = false;
                if (pos + dimension.names[i].length() < cond.length() && 
                    (isalnum(cond[pos + dimension.names[i].length()]) || 
                     cond[pos + dimension.names[i].length()] == '_')) validName = false;
                
                if (!validName) {
                    SyntaxError error;
                    error.type = SyntaxError::ERROR_INVALID_CONDITION;
                    error.file = result.sourceFile;
                    error.line = result.lineNumber;
                    error.column = 0;
                    error.message = "Неизвестное имя характеристики в условии: " + dimension.names[i];
                    error.context = result.condition;
                    syntaxErrors.push_back(error);
                    valid = false;
                }
                pos += dimension.names[i].length();
            }
        }
    }
    
    return valid;
}

bool UTF8MultiFileContentSource::validateReferences() {
    bool valid = true;
    
    for (const auto& [key, node] : storyNodesByFile) {
        const std::string& currentFile = key.first;
        int nodeId = key.second;
        
        for (size_t i = 0; i < node.choices.size(); ++i) {
            const auto& [next_node, choice_text, reference] = node.choices[i];
            
            if (reference.empty()) {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_REFERENCE;
                error.file = currentFile;
                error.line = node.lineNumber;
                error.column = 0;
                error.message = "Пустая ссылка в узле " + std::to_string(nodeId);
                syntaxErrors.push_back(error);
                valid = false;
                continue;
            }
            
            if (reference == "0") continue;
            
            auto [targetFile, targetId] = parseReference(reference, currentFile);
            
            if (targetId == 0 && targetFile.empty()) {
                SyntaxError error;
                error.type = SyntaxError::ERROR_INVALID_REFERENCE;
                error.file = currentFile;
                error.line = node.lineNumber;
                error.column = 0;
                error.message = "Неверный формат ссылки '" + reference + "' в узле " + 
                               std::to_string(nodeId);
                syntaxErrors.push_back(error);
                valid = false;
                continue;
            }
            
            auto it = storyNodesByFile.find({targetFile, targetId});
            if (it == storyNodesByFile.end()) {
                SyntaxError error;
                error.type = SyntaxError::ERROR_REFERENCE_NOT_FOUND;
                error.file = currentFile;
                error.line = node.lineNumber;
                error.column = 0;
                error.message = "Ссылка на несуществующий узел " + std::to_string(targetId) + 
                               " в файле " + targetFile + " из узла " + 
                               std::to_string(nodeId) + " файла " + currentFile;
                syntaxErrors.push_back(error);
                valid = false;
            }
        }
    }
    
    return valid;
}

std::vector<SyntaxError> UTF8MultiFileContentSource::validateUnreachableNodes() {
    std::vector<SyntaxError> unreachableErrors;
    
    if (storyNodesByFile.empty()) {
        return unreachableErrors;
    }
    
    std::string startFile = "начала.story";
    int startId = 1;
    
    auto startIt = storyNodesByFile.find({startFile, startId});
    if (startIt == storyNodesByFile.end()) {
        SyntaxError error;
        error.type = SyntaxError::ERROR_REFERENCE_NOT_FOUND;
        error.file = startFile;
        error.line = 1;
        error.column = 0;
        error.message = "Стартовый узел " + startFile + ":1 не найден!";
        syntaxErrors.push_back(error);
        return unreachableErrors;
    }
    
    std::set<std::pair<std::string, int>> reachable;
    std::vector<std::pair<std::string, int>> stack;
    
    stack.push_back({startFile, startId});
    reachable.insert({startFile, startId});
    
    while (!stack.empty()) {
        auto [file, id] = stack.back();
        stack.pop_back();
        
        auto it = storyNodesByFile.find({file, id});
        if (it == storyNodesByFile.end()) continue;
        
        // ИСПРАВЛЕНО: парсим reference, а не используем nextId (который всегда 0)
        for (const auto& choice : it->second.choices) {
            const auto& [nextId, text, reference] = choice;
            
            if (reference == "0") continue;
            
            std::string targetFile = file;
            int targetId = 0;
            
            size_t at_pos = reference.find('@');
            if (at_pos != std::string::npos) {
                std::string file_ref = reference.substr(0, at_pos);
                std::string id_str = reference.substr(at_pos + 1);
                
                file_ref.erase(0, file_ref.find_first_not_of(" \t"));
                file_ref.erase(file_ref.find_last_not_of(" \t") + 1);
                id_str.erase(0, id_str.find_first_not_of(" \t"));
                id_str.erase(id_str.find_last_not_of(" \t") + 1);
                
                if (file_ref.find('.') == std::string::npos && !file_ref.empty()) {
                    targetFile = file_ref + ".story";
                } else if (!file_ref.empty()) {
                    targetFile = file_ref;
                }
                
                try {
                    targetId = std::stoi(id_str);
                } catch (...) {
                    continue;
                }
            } else {
                try {
                    targetId = std::stoi(reference);
                    targetFile = file;
                } catch (...) {
                    continue;
                }
            }
            
            if (targetId == 0) continue;
            
            auto targetKey = std::make_pair(targetFile, targetId);
            if (reachable.find(targetKey) == reachable.end()) {
                reachable.insert(targetKey);
                stack.push_back(targetKey);
            }
        }
    }
    
    for (const auto& [key, node] : storyNodesByFile) {
        if (reachable.find(key) == reachable.end()) {
            SyntaxError error;
            error.type = SyntaxError::WARNING_BOM_DETECTED;
            error.file = key.first;
            error.line = node.lineNumber;
            error.column = 0;
            error.message = "НЕДОСТИЖИМЫЙ узел " + std::to_string(key.second) + 
                           " в файле " + key.first + " - нет пути от стартового узла";
            unreachableErrors.push_back(error);
        }
    }
    
    return unreachableErrors;
}

std::vector<SyntaxError> UTF8MultiFileContentSource::detectCycles() {
    std::vector<SyntaxError> cycleErrors;
    
    std::set<std::pair<std::string, int>> visited;
    std::set<std::pair<std::string, int>> recursionStack;
    
    std::function<void(const std::string&, int)> dfs = 
        [&](const std::string& file, int id) {
            auto key = std::make_pair(file, id);
            
            if (recursionStack.find(key) != recursionStack.end()) {
                SyntaxError error;
                error.type = SyntaxError::WARNING_BOM_DETECTED;
                error.file = file;
                error.line = 0;
                error.column = 0;
                error.message = "ОБНАРУЖЕН ЦИКЛ: узел " + std::to_string(id) + 
                               " в файле " + file + " ведёт сам на себя или образует цикл";
                cycleErrors.push_back(error);
                return;
            }
            
            if (visited.find(key) != visited.end()) {
                return;
            }
            
            visited.insert(key);
            recursionStack.insert(key);
            
            auto it = storyNodesByFile.find(key);
            if (it != storyNodesByFile.end()) {
                for (const auto& choice : it->second.choices) {
                    const auto& [nextId, text, reference] = choice;
                    if (reference == "0") continue;
                    
                    std::string targetFile = file;
                    int targetId = 0;
                    
                    size_t at_pos = reference.find('@');
                    if (at_pos != std::string::npos) {
                        std::string file_ref = reference.substr(0, at_pos);
                        std::string id_str = reference.substr(at_pos + 1);
                        
                        file_ref.erase(0, file_ref.find_first_not_of(" \t"));
                        file_ref.erase(file_ref.find_last_not_of(" \t") + 1);
                        id_str.erase(0, id_str.find_first_not_of(" \t"));
                        id_str.erase(id_str.find_last_not_of(" \t") + 1);
                        
                        if (file_ref.find('.') == std::string::npos && !file_ref.empty()) {
                            targetFile = file_ref + ".story";
                        } else if (!file_ref.empty()) {
                            targetFile = file_ref;
                        }
                        
                        try {
                            targetId = std::stoi(id_str);
                        } catch (...) {
                            continue;
                        }
                    } else {
                        try {
                            targetId = std::stoi(reference);
                            targetFile = file;
                        } catch (...) {
                            continue;
                        }
                    }
                    
                    if (targetId != 0) {
                        dfs(targetFile, targetId);
                    }
                }
            }
            
            recursionStack.erase(key);
        };
    
    dfs("начала.story", 1);
    
    return cycleErrors;
}

std::vector<SyntaxError> UTF8MultiFileContentSource::validateSyntax() {
    syntaxErrors.clear();
    
    if (!UTF8Path::exists(metadataFile)) {
        SyntaxError error;
        error.type = SyntaxError::ERROR_INVALID_FILE_REFERENCE;
        error.file = metadataFile;
        error.line = 0;
        error.column = 0;
        error.message = "Файл метаданных story.meta не найден";
        syntaxErrors.push_back(error);
    }
    
    loadStory();
    loadResults();
    validateReferences();
    
    auto unreachable = validateUnreachableNodes();
    syntaxErrors.insert(syntaxErrors.end(), unreachable.begin(), unreachable.end());
    
    auto cycles = detectCycles();
    syntaxErrors.insert(syntaxErrors.end(), cycles.begin(), cycles.end());
    
    return syntaxErrors;
}

bool UTF8MultiFileContentSource::fixWarnings() {
    bool fixed = false;
    
    validateSyntax();
    
    std::vector<SyntaxError> warnings;
    for (const auto& error : syntaxErrors) {
        if (error.isWarning()) {
            warnings.push_back(error);
        }
    }
    
    if (warnings.empty()) {
        return false;
    }
    
    writeWrappedLn("\nНайдено предупреждений: " + std::to_string(warnings.size()));
    writeWrappedLn("Попытка автоматического исправления...");
    
    std::set<std::string> filesToFix;
    for (const auto& warning : warnings) {
        if (warning.type == SyntaxError::WARNING_BOM_DETECTED) {
            std::string fullPath;
            
            if (warning.file.find(':') != std::string::npos || 
                warning.file.find(storyPath) == 0) {
                fullPath = warning.file;
            } else {
                fullPath = UTF8Path::combine(storyPath, warning.file);
            }
            
            std::replace(fullPath.begin(), fullPath.end(), '\\', '/');
            filesToFix.insert(fullPath);
        }
    }
    
    for (const auto& fullPath : filesToFix) {
        writeWrapped("  Обработка файла: " + fullPath);
        
        if (!UTF8Path::exists(fullPath)) {
            writeWrappedLn("  [X] Файл не найден: " + fullPath);
            continue;
        }
        
        std::wstring wfullPath = utf8_to_utf16(fullPath);
        
        std::ifstream infile(wfullPath.c_str(), std::ios::binary);
        if (!infile.is_open()) {
            writeWrappedLn("  [X] Не удалось открыть файл для чтения");
            continue;
        }
        
        std::string content;
        infile.seekg(0, std::ios::end);
        content.resize(infile.tellg());
        infile.seekg(0, std::ios::beg);
        infile.read(&content[0], content.size());
        infile.close();
        
        bool hasBOM = (content.size() >= 3 && 
                      (unsigned char)content[0] == 0xEF && 
                      (unsigned char)content[1] == 0xBB && 
                      (unsigned char)content[2] == 0xBF);
        
        if (!hasBOM) {
            writeWrappedLn("  [ ] BOM не найден, пропускаем");
            continue;
        }
        
        std::string contentWithoutBOM = content.substr(3);
        
        std::string backupPath = fullPath + ".bak";
        std::wstring wbackupPath = utf8_to_utf16(backupPath);
        
        try {
            std::ifstream src(wfullPath.c_str(), std::ios::binary);
            std::ofstream dst(wbackupPath.c_str(), std::ios::binary);
            if (src.is_open() && dst.is_open()) {
                dst << src.rdbuf();
                dst.close();
                src.close();
                writeWrappedLn("  [.] Создана резервная копия: " + backupPath);
            }
            
            std::ofstream outfile(wfullPath.c_str(), std::ios::binary | std::ios::trunc);
            if (!outfile.is_open()) {
                writeWrappedLn("  [X] Не удалось открыть файл для записи");
                if (UTF8Path::exists(backupPath)) {
                    std::ifstream backupSrc(wbackupPath.c_str(), std::ios::binary);
                    std::ofstream restoreDst(wfullPath.c_str(), std::ios::binary);
                    if (backupSrc.is_open() && restoreDst.is_open()) {
                        restoreDst << backupSrc.rdbuf();
                        restoreDst.close();
                        backupSrc.close();
                    }
                }
                continue;
            }
            
            outfile << contentWithoutBOM;
            outfile.close();
            
            writeWrappedLn("  [OK] BOM успешно удален из файла: " + fullPath);
            
            if (UTF8Path::exists(backupPath)) {
                fs::remove(utf8_to_utf16(backupPath));
            }
            
            fixed = true;
            
        } catch (const std::exception& e) {
            writeWrappedLn("  [X] Ошибка при обработке файла: " + std::string(e.what()));
        }
    }
    
    if (fixed) {
        writeWrappedLn("\nПовторная проверка синтаксиса...");
        syntaxErrors.clear();
        validateSyntax();
    }
    
    return fixed;
}

StoryMetadata UTF8MultiFileContentSource::getMetadata() const {
    return metadata;
}

std::string UTF8MultiFileContentSource::getSourceName() const {
    std::string result = metadata.title + " (автор: " + metadata.author + ")";
    if (!metadata.showScores || !metadata.showGain || !metadata.showFinal) {
        result += " [";
        std::vector<std::string> disabled;
        if (!metadata.showScores) disabled.push_back("скрыты при выборе");
        if (!metadata.showGain) disabled.push_back("скрыто получение");
        if (!metadata.showFinal) disabled.push_back("скрыт итог");
        
        for (size_t i = 0; i < disabled.size(); ++i) {
            if (i > 0) result += ", ";
            result += disabled[i];
        }
        result += "]";
    }
    return result;
}

ScoreDimension UTF8MultiFileContentSource::getScoreDimension() const {
    return dimension;
}

StoryNode UTF8MultiFileContentSource::getResolvedNode(const std::string& file, int id) {
    auto it = storyNodesByFile.find({file, id});
    if (it == storyNodesByFile.end()) {
        return StoryNode();
    }
    
    StoryNode node = it->second;
    
    for (auto& choice : node.choices) {
        std::string reference = std::get<2>(choice);
        if (reference == "0") {
            std::get<0>(choice) = 0;
            continue;
        }
        
        auto [targetFile, targetId] = parseReference(reference, file);
        std::get<0>(choice) = targetId;
    }
    
    return node;
}

StoryNode UTF8MultiFileContentSource::getResolvedNode(int id) {
    auto it = storyNodes.find(id);
    if (it != storyNodes.end()) {
        return getResolvedNode(it->second.sourceFile, id);
    }
    return StoryNode();
}

std::string UTF8MultiFileContentSource::interpretResults(const std::vector<int>& scores) {
    for (const auto& result : results) {
        if (result.isDefault) continue;
        if (evaluateCondition(result.condition, scores)) {
            return result.description;
        }
    }
    
    for (const auto& result : results) {
        if (result.isDefault) {
            return result.description;
        }
    }
    
    return "";
}

void UTF8MultiFileContentSource::printAllErrors() {
    if (syntaxErrors.empty()) {
        writeWrappedLn("\n[OK] Синтаксических ошибок не обнаружено!");
        return;
    }
    
    int errorCount = 0;
    int warningCount = 0;
    
    for (const auto& error : syntaxErrors) {
        if (error.isWarning()) {
            warningCount++;
        } else {
            errorCount++;
        }
    }
    
    std::wostringstream buffer;
    
    buffer << L"\n========================================\n";
    buffer << L"     РЕЗУЛЬТАТЫ ПРОВЕРКИ СИНТАКСИСА    \n";
    buffer << L"========================================\n";
    buffer << utf8ToWide("Ошибок: " + std::to_string(errorCount) + 
                         ", предупреждений: " + std::to_string(warningCount)) << L"\n\n";
    
    std::map<std::string, std::vector<SyntaxError>> errorsByFile;
    for (const auto& error : syntaxErrors) {
        errorsByFile[error.file].push_back(error);
    }
    
    for (const auto& [file, fileErrors] : errorsByFile) {
        buffer << utf8ToWide("[FILE] " + file) << L"\n";
        
        for (const auto& error : fileErrors) {
            if (error.isWarning()) {
                buffer << L"  [!] " << utf8ToWide(error.message) << L"\n";
                buffer << L"      Файл: " << utf8ToWide(error.file) << L", строка: " << error.line;
                if (error.column > 0) {
                    buffer << L", позиция: " << error.column;
                }
                buffer << L"\n";
                if (!error.context.empty()) {
                    buffer << L"      Контекст: " << utf8ToWide(error.context) << L"\n";
                }
            } else {
                buffer << L"  [X] ОШИБКА: " << utf8ToWide(error.getTypeString()) << L"\n";
                buffer << L"      Файл: " << utf8ToWide(error.file) << L"\n";
                buffer << L"      Строка: " << error.line;
                if (error.column > 0) {
                    buffer << L", позиция: " << error.column;
                }
                buffer << L"\n";
                if (!error.context.empty()) {
                    buffer << L"      Контекст: " << utf8ToWide(error.context) << L"\n";
                }
                buffer << L"      " << utf8ToWide(error.message) << L"\n";
            }
        }
        buffer << L"\n";
    }
    
    writeToConsole(buffer.str());
}