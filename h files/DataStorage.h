#pragma once
#include <string>
#include "Branch.h"
#include <memory>
#include <vector>

class DataStorage {
public:
	static void save(const std::vector<std::unique_ptr<Branch>>& branches, const std::string& fileName);
	static void load(std::vector<std::unique_ptr<Branch>>& branches, const std::string& fileName);
};
