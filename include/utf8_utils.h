#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <windows.h>
#include <fstream>  // Добавьте если используется

namespace fs = std::filesystem;

// Конвертер для UTF-8 <-> UTF-16
std::wstring utf8_to_utf16(const std::string& utf8);
std::string utf16_to_utf8(const std::wstring& wstr);

// Класс для работы с путями в UTF-8
class UTF8Path {
public:
    static bool exists(const std::string& utf8_path);
    static bool create_directories(const std::string& utf8_path);
    static std::vector<std::string> list_directory(const std::string& utf8_path);
    static std::vector<std::string> list_directories(const std::string& utf8_path);
    static std::string get_extension(const std::string& utf8_path);
    static std::string get_filename(const std::string& utf8_path);
    static std::string get_stem(const std::string& utf8_path);
    static std::string combine(const std::string& utf8_dir, const std::string& utf8_file);
    static std::string get_directory(const std::string& utf8_path);
};