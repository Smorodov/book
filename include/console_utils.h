#pragma once
#include <string>
#include <windows.h>
#include <vector>
#include <sstream>

void setupConsole();
void clearScreen();
void pause();
void waitForKey();
void pause_winapi();
std::string read_input_winapi();
std::string readConsoleLine();
bool is_affirmative(const std::string& input);
bool is_valid_folder_name(const std::string& name);

void writeToConsole(const std::string& utf8String);
void writeToConsole(const std::wstring& wideString);
void writeToConsoleLn(const std::string& utf8String);
void writeToConsoleLn(const std::wstring& wideString);

std::wstring utf8ToWide(const std::string& utf8String);
std::string wideToUtf8(const std::wstring& wideString);

void writeWrapped(const std::string& text, int indent = 0);
void writeWrappedLn(const std::string& text, int indent = 0);
int getConsoleWidth();
void setConsoleWidth(int width = 0);
std::vector<std::string> wrapText(const std::string& text, int maxWidth);