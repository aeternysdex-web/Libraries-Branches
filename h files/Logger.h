#pragma once
#include <string>

// Журнал событий (.log): одна строка на событие, записи только добавляются в конец файла
class Logger {
private:
    std::string fileName;
    bool warned = false;

    void warnOnce();

public:
    explicit Logger(const std::string& logFileName);

    void write(const std::string& event, const std::string& details);
};
