#pragma once
#include <string>
#include "Branch.h"
#include "Collection.h"

// Файл базы данных сериализ. + десериализ.
class DataStorage {
public:
    static void save(const Collection<Branch>& branches, const std::string& fileName);
    static void load(Collection<Branch>& branches, const std::string& fileName);
};
