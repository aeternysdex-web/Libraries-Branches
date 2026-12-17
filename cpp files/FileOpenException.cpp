#include "FileOpenException.h"
#include <format>

FileOpenException::FileOpenException(const std::string& message)
    : LibraryException(std::format("Ошибка открытия файла: {}", message)) {}
