#pragma once
#include <string>
#include <vector>
#include <map>
#include <tuple>

struct StoryNode {
    int id = 0;
    std::string text;
    std::vector<std::tuple<int, std::string, std::string>> choices;
    std::map<int, std::vector<int>> scores;
    std::string sourceFile;
    int lineNumber = 0;
};

struct ResultInterpretation {
    std::string condition;
    std::string description;
    std::string sourceFile;
    int lineNumber = 0;
    bool isDefault = false;
};

struct StoryMetadata {
    std::string title = "Без названия";
    std::string author = "Неизвестен";
    std::string version = "1.0";
    std::string description;
    std::vector<std::string> files;
    std::map<std::string, std::string> fileDescriptions;
    
    bool showScores = true;
    bool showGain = true;
    bool showFinal = true;
};

struct ScoreDimension {
    int size = 0;
    std::vector<std::string> names;
};

// Структура для хранения информации об ошибке
struct SyntaxError {
    enum ErrorType {
        ERROR_NONE,
        ERROR_INVALID_ID,
        ERROR_DUPLICATE_ID,
        ERROR_INVALID_REFERENCE,
        ERROR_REFERENCE_NOT_FOUND,
        ERROR_INVALID_SCORE_VECTOR,
        ERROR_SCORE_DIMENSION_MISMATCH,
        ERROR_INVALID_CONDITION,
        ERROR_MISSING_COLON,
        ERROR_INVALID_CHOICE_FORMAT,
        ERROR_INVALID_METADATA_KEY,
        ERROR_INVALID_METADATA_VALUE,
        ERROR_EMPTY_NODE,
        ERROR_NO_CHOICES,
        ERROR_INVALID_FILE_REFERENCE,
        WARNING_BOM_DETECTED
    };
    
    ErrorType type;
    std::string file;
    int line;
    int column;
    std::string message;
    std::string context;
    
    bool isWarning() const;
    std::string getTypeString() const;
    void print(bool detailed = true) const;
};