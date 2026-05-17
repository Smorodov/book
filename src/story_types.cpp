#include "../include/story_types.h"
#include "../include/console_utils.h"
#include <iostream>
#include <sstream>

bool SyntaxError::isWarning() const {
    return type == WARNING_BOM_DETECTED;
}

std::string SyntaxError::getTypeString() const {
    if (isWarning()) return "ПРЕДУПРЕЖДЕНИЕ";
    
    switch (type) {
        case ERROR_INVALID_ID: return "Неверный формат ID";
        case ERROR_DUPLICATE_ID: return "Дубликат ID";
        case ERROR_INVALID_REFERENCE: return "Неверный формат ссылки";
        case ERROR_REFERENCE_NOT_FOUND: return "Ссылка на несуществующий узел";
        case ERROR_INVALID_SCORE_VECTOR: return "Неверный формат вектора очков";
        case ERROR_SCORE_DIMENSION_MISMATCH: return "Несоответствие размерности вектора очков";
        case ERROR_INVALID_CONDITION: return "Неверный формат условия";
        case ERROR_MISSING_COLON: return "Отсутствует двоеточие";
        case ERROR_INVALID_CHOICE_FORMAT: return "Неверный формат выбора";
        case ERROR_INVALID_METADATA_KEY: return "Неизвестный ключ метаданных";
        case ERROR_INVALID_METADATA_VALUE: return "Неверное значение метаданных";
        case ERROR_EMPTY_NODE: return "Пустой узел";
        case ERROR_NO_CHOICES: return "Узел не имеет выборов";
        case ERROR_INVALID_FILE_REFERENCE: return "Неверная ссылка на файл";
        default: return "Неизвестная ошибка";
    }
}

void SyntaxError::print(bool detailed) const {
    std::ostringstream buffer;
    
    if (isWarning()) {
        buffer << "\n[!] ПРЕДУПРЕЖДЕНИЕ: " << message << "\n";
        buffer << "    Файл: " << file << ", строка: " << line;
        if (column > 0) {
            buffer << ", позиция: " << column;
        }
        buffer << "\n";
        if (!context.empty() && detailed) {
            buffer << "    Контекст: " << context << "\n";
        }
        writeWrapped(buffer.str());
    } else {
        buffer << "\n";
        buffer << "========================================\n";
        buffer << "[X] ОШИБКА: " << getTypeString() << "\n";
        buffer << "    Файл: " << file << "\n";
        buffer << "    Строка: " << line;
        if (column > 0) {
            buffer << ", позиция: " << column;
        }
        buffer << "\n";
        if (!context.empty() && detailed) {
            buffer << "    Контекст: " << context << "\n";
        }
        buffer << "    " << message << "\n";
        buffer << "========================================\n";
        writeToConsole(buffer.str());
    }
}