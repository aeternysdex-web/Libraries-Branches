#pragma once
#include <string>
#include "Branch.h"
#include "Collection.h"

// Пользовательский отчёт (.txt): читает человек, обратно программа его не загружает
class ReportWriter {
public:
    static void write(const Collection<Branch>& branches, const std::string& fileName);
};
