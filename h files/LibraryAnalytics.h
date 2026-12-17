#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Branch.h"

class LibraryAnalytics {
public:
    static void searchByCriteria(const std::vector<std::unique_ptr<Branch>>& branches,
        const std::string& titleSubstring,
        const std::string& typeFilter,
        int minYear, int maxYear);

    static void showSortedItems(const std::vector<std::unique_ptr<Branch>>& branches,
        int sortMode, int currentYear);

    static void showMinMaxStats(const std::vector<std::unique_ptr<Branch>>& branches,
        int currentYear);

    static void showCountsByCondition(const std::vector<std::unique_ptr<Branch>>& branches,
        int refYear, int currentYear);

    static void showGroupedByType(const std::vector<std::unique_ptr<Branch>>& branches);
    static void showBooksGroupedByAuthor(const std::vector<std::unique_ptr<Branch>>& branches);
    static void showBooksGroupedByGenre(const std::vector<std::unique_ptr<Branch>>& branches);

    static void showStatistics(const std::vector<std::unique_ptr<Branch>>& branches,
        int currentYear);
};