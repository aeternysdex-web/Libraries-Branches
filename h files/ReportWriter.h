#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Branch.h"

class ReportWriter {
public:
    static void write(const std::vector<std::unique_ptr<Branch>>& branches, const std::string& fileName);
};
