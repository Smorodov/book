#include "../include/console_utils.h"
#include "../include/utf8_utils.h"
#include <iostream>
#include <algorithm>
#include <locale>
#include <vector>
#include <sstream>
#include <conio.h>

static HANDLE g_hConsole = nullptr;
static int g_consoleWidth = 0;

void setupConsole() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    g_hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    
    DWORD dwMode = 0;
    GetConsoleMode(g_hConsole, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(g_hConsole, dwMode);
    
    setlocale(LC_ALL, "ru_RU.UTF-8");
    
    CONSOLE_FONT_INFOEX cfi;
    cfi.cbSize = sizeof(cfi);
    cfi.nFont = 0;
    cfi.dwFontSize.X = 0;
    cfi.dwFontSize.Y = 20;
    cfi.FontFamily = FF_DONTCARE;
    cfi.FontWeight = FW_NORMAL;
    wcscpy_s(cfi.FaceName, L"Consolas");
    SetCurrentConsoleFontEx(g_hConsole, FALSE, &cfi);
    
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    GetConsoleScreenBufferInfo(g_hConsole, &csbi);
    COORD bufferSize;
    bufferSize.X = 120;
    bufferSize.Y = csbi.dwSize.Y;
    SetConsoleScreenBufferSize(g_hConsole, bufferSize);
    
    SMALL_RECT windowRect = {0, 0, 119, (short)(csbi.dwSize.Y - 1)};
    SetConsoleWindowInfo(g_hConsole, TRUE, &windowRect);
    
    SetConsoleTitleW(L"Интерактивная книга");
}

void clearScreen() {
    system("cls");
}

void pause() {
    writeToConsoleLn("\nНажмите Enter для продолжения...");
    std::cin.get();
}

void waitForKey() {
    writeToConsoleLn("\nНажмите любую клавишу для продолжения...");
    _getch();
}

void pause_winapi() {
    writeToConsoleLn("\nНажмите Enter для продолжения...");
    FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    read_input_winapi();
}

std::string read_input_winapi() {
    const int BUFFER_SIZE = 1024;
    wchar_t buffer[BUFFER_SIZE];
    DWORD chars_read;
    
    HANDLE hStdIn = GetStdHandle(STD_INPUT_HANDLE);
    if (hStdIn == INVALID_HANDLE_VALUE) {
        return "";
    }
    
    FlushConsoleInputBuffer(hStdIn);
    
    if (!ReadConsoleW(hStdIn, buffer, BUFFER_SIZE - 1, &chars_read, NULL)) {
        return "";
    }
    
    if (chars_read >= 2 && buffer[chars_read - 2] == L'\r' && buffer[chars_read - 1] == L'\n') {
        chars_read -= 2;
    } else if (chars_read >= 1 && (buffer[chars_read - 1] == L'\r' || buffer[chars_read - 1] == L'\n')) {
        chars_read -= 1;
    }
    
    while (chars_read > 0 && (buffer[chars_read - 1] == L' ' || buffer[chars_read - 1] == L'\t')) {
        chars_read--;
    }
    
    int start = 0;
    while (start < chars_read && (buffer[start] == L' ' || buffer[start] == L'\t')) {
        start++;
    }
    
    if (start >= chars_read) {
        return "";
    }
    
    buffer[chars_read] = L'\0';
    
    int utf8_size = WideCharToMultiByte(CP_UTF8, 0, buffer + start, chars_read - start, NULL, 0, NULL, NULL);
    if (utf8_size == 0) {
        return "";
    }
    
    std::string result(utf8_size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, buffer + start, chars_read - start, &result[0], utf8_size, NULL, NULL);
    
    return result;
}

std::string readConsoleLine() {
    return read_input_winapi();
}

bool is_affirmative(const std::string& input) {
    std::string lower = input;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    
    return (lower == "д" || lower == "l" || lower == "y" || 
            lower == "да" || lower == "yes" || lower == "1" ||
            lower == "дa" || lower == "lf" || lower == "+" ||
            lower == "ye" || lower == "da");
}

bool is_valid_folder_name(const std::string& name) {
    if (name.empty()) return false;
    
    std::wstring wname = utf8_to_utf16(name);
    std::wstring invalidChars = L"\\/:*?\"<>|";
    
    for (wchar_t c : wname) {
        if (invalidChars.find(c) != std::wstring::npos) {
            return false;
        }
        if (c < 32) {
            return false;
        }
    }
    
    if (!wname.empty() && (wname.back() == L'.' || wname.back() == L' ')) {
        return false;
    }
    
    return true;
}

std::wstring utf8ToWide(const std::string& utf8String) {
    if (utf8String.empty()) return L"";
    
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, utf8String.c_str(), (int)utf8String.size(), NULL, 0);
    std::wstring result(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8String.c_str(), (int)utf8String.size(), &result[0], size_needed);
    return result;
}

std::string wideToUtf8(const std::wstring& wideString) {
    if (wideString.empty()) return "";
    
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, wideString.c_str(), (int)wideString.size(), NULL, 0, NULL, NULL);
    std::string result(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, wideString.c_str(), (int)wideString.size(), &result[0], size_needed, NULL, NULL);
    return result;
}

void writeToConsole(const std::string& utf8String) {
    if (g_hConsole == nullptr) {
        g_hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    }
    std::wstring wide = utf8ToWide(utf8String);
    WriteConsoleW(g_hConsole, wide.c_str(), static_cast<DWORD>(wide.size()), nullptr, nullptr);
}

void writeToConsole(const std::wstring& wideString) {
    if (g_hConsole == nullptr) {
        g_hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    }
    WriteConsoleW(g_hConsole, wideString.c_str(), static_cast<DWORD>(wideString.size()), nullptr, nullptr);
}

void writeToConsoleLn(const std::string& utf8String) {
    writeToConsole(utf8String);
    writeToConsole(L"\n");
}

void writeToConsoleLn(const std::wstring& wideString) {
    writeToConsole(wideString);
    writeToConsole(L"\n");
}

int getConsoleWidth() {
    if (g_consoleWidth > 0) return g_consoleWidth;
    
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
        int width = csbi.srWindow.Right - csbi.srWindow.Left + 1;
        if (width > 10) return width - 1;
        return csbi.dwSize.X - 1;
    }
    return 79;
}

void setConsoleWidth(int width) {
    g_consoleWidth = width;
}

std::vector<std::string> wrapText(const std::string& text, int maxWidth) {
    std::vector<std::string> lines;
    
    if (text.empty()) {
        return lines;
    }
    
    std::stringstream ss(text);
    std::string word;
    std::string currentLine;
    
    while (ss >> word) {
        size_t newLength = currentLine.length() + word.length();
        if (!currentLine.empty()) {
            newLength += 1;
        }
        
        if (newLength > static_cast<size_t>(maxWidth)) {
            if (!currentLine.empty()) {
                lines.push_back(currentLine);
                currentLine = word;
            } else {
                for (size_t i = 0; i < word.length(); i += maxWidth) {
                    lines.push_back(word.substr(i, maxWidth));
                }
                currentLine = "";
            }
        } else {
            if (!currentLine.empty()) {
                currentLine += " ";
            }
            currentLine += word;
        }
    }
    
    if (!currentLine.empty()) {
        lines.push_back(currentLine);
    }
    
    if (lines.empty() && !text.empty()) {
        lines.push_back(text);
    }
    
    return lines;
}

void writeWrapped(const std::string& text, int indent) {
    int maxWidth = getConsoleWidth() - indent;
    if (maxWidth < 20) maxWidth = 20;
    
    auto lines = wrapText(text, maxWidth);
    
    std::string indentStr(indent, ' ');
    std::wstring windentStr = utf8ToWide(indentStr);
    
    std::wostringstream buffer;
    for (const auto& line : lines) {
        if (indent > 0) {
            buffer << windentStr;
        }
        buffer << utf8ToWide(line) << L"\n";
    }
    writeToConsole(buffer.str());
}

void writeWrappedLn(const std::string& text, int indent) {
    writeWrapped(text, indent);
}