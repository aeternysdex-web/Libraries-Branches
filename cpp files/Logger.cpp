#include "Logger.h"
#include "DateTime.h"
#include <fstream>
#include <iostream>
using namespace std;

Logger::Logger(const string& logFileName) : fileName(logFileName) {}

// Если журнал не пишется, программа продолжает работу и предупреждает один раз
void Logger::warnOnce() {
    if (warned) return;
    warned = true;
    cout << "Предупреждение: не удаётся записать журнал в файл \"" << fileName << "\".\n";
}

void Logger::write(const string& event, const string& details) {
    string line = details;
    for (char& c : line) {
        if (c == '\n' || c == '\r') c = ' ';   // одно событие = одна строка
    }

    ofstream file(fileName, ios::app);         // дописываем в конец, старое не стираем
    if (!file) {
        warnOnce();
        return;
    }
    file << currentDateTime() << " | " << event << " | " << line << "\n";
    file.close();
    if (!file) warnOnce();
}
