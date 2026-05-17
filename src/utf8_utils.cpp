#include "../include/utf8_utils.h"
#include <iostream>
#include <fstream>
#include <algorithm>

std::wstring utf8_to_utf16(const std::string& utf8) {
    if (utf8.empty()) return std::wstring();
    
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), NULL, 0);
    std::wstring wstr(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), &wstr[0], size_needed);
    return wstr;
}

std::string utf16_to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string str(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &str[0], size_needed, NULL, NULL);
    return str;
}

bool UTF8Path::exists(const std::string& utf8_path) {
    return fs::exists(utf8_to_utf16(utf8_path));
}

bool UTF8Path::create_directories(const std::string& utf8_path) {
    return fs::create_directories(utf8_to_utf16(utf8_path));
}

std::vector<std::string> UTF8Path::list_directory(const std::string& utf8_path) {
    std::vector<std::string> result;
    try {
        for (const auto& entry : fs::directory_iterator(utf8_to_utf16(utf8_path))) {
            result.push_back(utf16_to_utf8(entry.path().filename().wstring()));
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
    }
    return result;
}

std::vector<std::string> UTF8Path::list_directories(const std::string& utf8_path) {
    std::vector<std::string> result;
    try {
        for (const auto& entry : fs::directory_iterator(utf8_to_utf16(utf8_path))) {
            if (entry.is_directory()) {
                result.push_back(utf16_to_utf8(entry.path().filename().wstring()));
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
    }
    return result;
}

std::string UTF8Path::get_extension(const std::string& utf8_path) {
    fs::path path = utf8_to_utf16(utf8_path);
    return utf16_to_utf8(path.extension().wstring());
}

std::string UTF8Path::get_filename(const std::string& utf8_path) {
    fs::path path = utf8_to_utf16(utf8_path);
    return utf16_to_utf8(path.filename().wstring());
}

std::string UTF8Path::get_stem(const std::string& utf8_path) {
    fs::path path = utf8_to_utf16(utf8_path);
    return utf16_to_utf8(path.stem().wstring());
}

std::string UTF8Path::combine(const std::string& utf8_dir, const std::string& utf8_file) {
    fs::path dir = utf8_to_utf16(utf8_dir);
    fs::path file = utf8_to_utf16(utf8_file);
    return utf16_to_utf8((dir / file).wstring());
}

std::string UTF8Path::get_directory(const std::string& utf8_path) {
    fs::path path = utf8_to_utf16(utf8_path);
    return utf16_to_utf8(path.parent_path().wstring());
}