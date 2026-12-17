#include "LibraryAnalytics.h"
#include "Book.h"
#include "LibraryTemplates.h"
#include "Magazine.h"
#include "Newspaper.h"
#include <algorithm>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <numeric>
#include <sstream>
#include <vector>
using namespace std;

namespace {
    // Собирает указатели на все издания сети в один vector (для sort, min/max, поиска)
    vector<const LibraryItem*> collectAllItems(const vector<unique_ptr<Branch>>& branches) {
        vector<const LibraryItem*> all;
        for_each(branches.begin(), branches.end(), [&all](const unique_ptr<Branch>& branch) {
            for_each(branch->begin(), branch->end(), [&all](const unique_ptr<LibraryItem>& item) {
                all.push_back(item.get());
                });
            });
        return all;
    }

    vector<const Book*> collectAllBooks(const vector<unique_ptr<Branch>>& branches) {
        vector<const Book*> books;
        for (const auto& branch : branches) {
            auto branchBooks = collectByType<Book>(*branch);
            books.insert(books.end(), branchBooks.begin(), branchBooks.end());
        }
        return books;
    }

    // Считает стоимость утери без вывода подробного текста расчёта на экран
    double getLossCostSilent(const LibraryItem& item, int currentYear) {
        ostringstream sink;
        return item.calculateLossCost(currentYear, sink);
    }

    void printShortItem(const LibraryItem* item, int currentYear) {
        cout << "  [" << item->getType() << "] ID " << item->getId()
            << " | «" << item->getTitle() << "» | " << item->getYear()
            << " г. | утер.: " << getLossCostSilent(*item, currentYear) << " руб.\n";
    }
}

void LibraryAnalytics::searchByCriteria(const vector<unique_ptr<Branch>>& branches,
    const string& titleSubstring, const string& typeFilter, int minYear, int maxYear) {
    cout << "\n--- Результаты поиска по критериям ---\n";
    auto all = collectAllItems(branches);

    auto matches = filterPointers(all, [&titleSubstring, &typeFilter, minYear, maxYear](const LibraryItem* item) {
        bool okTitle = titleSubstring.empty() || item->getTitle().find(titleSubstring) != string::npos;
        bool okType = typeFilter.empty() || item->getType() == typeFilter;
        bool okYear = item->getYear() >= minYear && item->getYear() <= maxYear;
        return okTitle && okType && okYear;
        });

    if (matches.empty()) {
        cout << "По заданным критериям ничего не найдено.\n";
        return;
    }
    cout << "Найдено изданий: " << matches.size() << "\n";
    for_each(matches.begin(), matches.end(), [](const LibraryItem* item) {
        cout << "  [" << item->getType() << "] ID " << item->getId()
            << ": «" << item->getTitle() << "», " << item->getYear() << " г.\n";
        });
}

void LibraryAnalytics::showSortedItems(const vector<unique_ptr<Branch>>& branches, int sortMode, int currentYear) {
    auto items = collectAllItems(branches);
    if (items.empty()) {
        cout << "В сети нет изданий для сортировки.\n";
        return;
    }

    switch (sortMode) {
    case 1:
        sort(items.begin(), items.end(), [](const LibraryItem* a, const LibraryItem* b) {
            return a->getYear() < b->getYear();
            });
        cout << "\n--- Сортировка по году выпуска (сначала старые) ---\n";
        break;
    case 2:
        sort(items.begin(), items.end(), [](const LibraryItem* a, const LibraryItem* b) {
            return a->getYear() > b->getYear();
            });
        cout << "\n--- Сортировка по году выпуска (сначала новые) ---\n";
        break;
    case 3:
        sort(items.begin(), items.end(), [](const LibraryItem* a, const LibraryItem* b) {
            return a->getTitle() < b->getTitle();
            });
        cout << "\n--- Сортировка по названию (А-Я) ---\n";
        break;
    case 4:
        sort(items.begin(), items.end(), [currentYear](const LibraryItem* a, const LibraryItem* b) {
            return getLossCostSilent(*a, currentYear) > getLossCostSilent(*b, currentYear);
            });
        cout << "\n--- Сортировка по стоимости утери (по убыванию) ---\n";
        break;
    default:
        sort(items.begin(), items.end(), [](const LibraryItem* a, const LibraryItem* b) {
            return a->getId() < b->getId();
            });
        cout << "\n--- Сортировка по ID (по возрастанию) ---\n";
        break;
    }

    for_each(items.begin(), items.end(), [currentYear](const LibraryItem* item) {
        printShortItem(item, currentYear);
        });
}

void LibraryAnalytics::showMinMaxStats(const vector<unique_ptr<Branch>>& branches, int currentYear) {
    cout << "\n--- Минимальные и максимальные характеристики ---\n";
    auto items = collectAllItems(branches);
    if (items.empty()) {
        cout << "В сети нет изданий.\n";
        return;
    }

    auto oldestIt = min_element(items.begin(), items.end(), [](const LibraryItem* a, const LibraryItem* b) {
        return a->getYear() < b->getYear();
        });
    auto newestIt = max_element(items.begin(), items.end(), [](const LibraryItem* a, const LibraryItem* b) {
        return a->getYear() < b->getYear();
        });

    cout << "Самое старое издание: [" << (*oldestIt)->getType() << "] «"
        << (*oldestIt)->getTitle() << "» (" << (*oldestIt)->getYear() << " г.)\n";
    cout << "Самое новое издание:  [" << (*newestIt)->getType() << "] «"
        << (*newestIt)->getTitle() << "» (" << (*newestIt)->getYear() << " г.)\n";

    auto minCostIt = min_element(items.begin(), items.end(), [currentYear](const LibraryItem* a, const LibraryItem* b) {
        return getLossCostSilent(*a, currentYear) < getLossCostSilent(*b, currentYear);
        });
    auto maxCostIt = max_element(items.begin(), items.end(), [currentYear](const LibraryItem* a, const LibraryItem* b) {
        return getLossCostSilent(*a, currentYear) < getLossCostSilent(*b, currentYear);
        });

    cout << "Мин. стоимость утери: «" << (*minCostIt)->getTitle() << "» — "
        << getLossCostSilent(**minCostIt, currentYear) << " руб.\n";
    cout << "Макс. стоимость утери: «" << (*maxCostIt)->getTitle() << "» — "
        << getLossCostSilent(**maxCostIt, currentYear) << " руб.\n";

    auto books = collectAllBooks(branches);
    if (!books.empty()) {
        auto thinIt = min_element(books.begin(), books.end(), [](const Book* a, const Book* b) {
            return a->getPageCount() < b->getPageCount();
            });
        auto thickIt = max_element(books.begin(), books.end(), [](const Book* a, const Book* b) {
            return a->getPageCount() < b->getPageCount();
            });
        cout << "Самая тонкая книга: «" << (*thinIt)->getTitle() << "» (" << (*thinIt)->getPageCount() << " стр.)\n";
        cout << "Самая объёмная книга: «" << (*thickIt)->getTitle() << "» (" << (*thickIt)->getPageCount() << " стр.)\n";
    }
}

void LibraryAnalytics::showCountsByCondition(const vector<unique_ptr<Branch>>& branches, int refYear, int currentYear) {
    cout << "\n--- Подсчёт объектов по условиям ---\n";
    auto items = collectAllItems(branches);
    if (items.empty()) {
        cout << "В сети нет изданий.\n";
        return;
    }

    auto upToRef = count_if(items.begin(), items.end(), [refYear](const LibraryItem* item) {
        return item->getYear() <= refYear;
        });
    auto afterRef = count_if(items.begin(), items.end(), [refYear](const LibraryItem* item) {
        return item->getYear() > refYear;
        });

    vector<int> years;
    years.reserve(items.size());
    transform(items.begin(), items.end(), back_inserter(years), [](const LibraryItem* item) {
        return item->getYear();
        });
    auto exactYearCount = count(years.begin(), years.end(), refYear);

    auto books = collectAllBooks(branches);
    auto thickBooks = count_if(books.begin(), books.end(), [](const Book* b) {
        return b->getPageCount() > 500;
        });

    auto papersCount = count_if(items.begin(), items.end(), [currentYear](const LibraryItem* item) {
        const auto* paper = dynamic_cast<const Newspaper*>(item);
        return paper != nullptr && paper->canTakeHome(currentYear);
        });

    cout << "Изданий " << refYear << " г. и раньше: " << upToRef << "\n";
    cout << "Изданий позже " << refYear << " г.: " << afterRef << "\n";
    cout << "Изданий ровно " << refYear << " г.: " << exactYearCount << "\n";
    cout << "Объёмных книг (> 500 стр.): " << thickBooks << "\n";
    cout << "Газет, разрешённых к выносу домой: " << papersCount << "\n";
}

void LibraryAnalytics::showGroupedByType(const vector<unique_ptr<Branch>>& branches) {
    cout << "\n--- Группировка изданий по типу (std::map) ---\n";
    map<string, vector<const LibraryItem*>, less<>> byType;

    auto all = collectAllItems(branches);
    for_each(all.begin(), all.end(), [&byType](const LibraryItem* item) {
        byType[item->getType()].push_back(item);
        });

    if (byType.empty()) {
        cout << "Нет изданий.\n";
        return;
    }
    for_each(byType.begin(), byType.end(), [](const auto& entry) {
        cout << entry.first << " (" << entry.second.size() << "):\n";
        for (const LibraryItem* item : entry.second) {
            cout << "  - ID " << item->getId() << ": «" << item->getTitle() << "», " << item->getYear() << " г.\n";
        }
        });
}

void LibraryAnalytics::showBooksGroupedByAuthor(const vector<unique_ptr<Branch>>& branches) {
    cout << "\n--- Группировка книг по авторам (std::map) ---\n";
    map<string, vector<const Book*>, less<>> byAuthor;

    auto books = collectAllBooks(branches);
    for_each(books.begin(), books.end(), [&byAuthor](const Book* book) {
        byAuthor[book->getAuthor()].push_back(book);
        });

    if (byAuthor.empty()) {
        cout << "Книг нет.\n";
        return;
    }
    for_each(byAuthor.begin(), byAuthor.end(), [](const auto& entry) {
        cout << entry.first << " (книг: " << entry.second.size() << "):\n";
        for (const Book* b : entry.second) {
            cout << "  - «" << b->getTitle() << "» (" << b->getGenre() << ", " << b->getYear() << " г.)\n";
        }
        });
}

void LibraryAnalytics::showBooksGroupedByGenre(const vector<unique_ptr<Branch>>& branches) {
    cout << "\n--- Группировка книг по жанрам (std::map) ---\n";
    map<string, vector<const Book*>, less<>> byGenre;

    auto books = collectAllBooks(branches);
    for_each(books.begin(), books.end(), [&byGenre](const Book* book) {
        byGenre[book->getGenre()].push_back(book);
        });

    if (byGenre.empty()) {
        cout << "Книг нет.\n";
        return;
    }
    for_each(byGenre.begin(), byGenre.end(), [](const auto& entry) {
        cout << entry.first << " (книг: " << entry.second.size() << "):\n";
        for (const Book* b : entry.second) {
            cout << "  - «" << b->getTitle() << "» — " << b->getAuthor() << "\n";
        }
        });
}

void LibraryAnalytics::showStatistics(const vector<unique_ptr<Branch>>& branches, int currentYear) {
    cout << "\n=== Статистическая информация о сети ===\n";
    auto items = collectAllItems(branches);

    int totalCapacity = accumulate(branches.begin(), branches.end(), 0,
        [](int sum, const unique_ptr<Branch>& b) { return sum + b->getCapacity(); });
    auto totalItems = static_cast<int>(items.size());
    double fillPercent = totalCapacity > 0 ? (100.0 * totalItems / totalCapacity) : 0.0;

    cout << "Филиалов: " << branches.size() << "\n";
    cout << "Всего изданий: " << totalItems << " / " << totalCapacity
        << " (загруженность: " << fillPercent << "%)\n";

    if (items.empty()) return;

    double totalLoss = accumulate(items.begin(), items.end(), 0.0,
        [currentYear](double sum, const LibraryItem* item) {
            return sum + getLossCostSilent(*item, currentYear);
        });
    cout << "Суммарная оценочная стоимость фонда (при утере): " << totalLoss << " руб.\n";
    cout << "Средняя стоимость утери одного издания: " << (totalLoss / items.size()) << " руб.\n";

    bool hasRarity = any_of(items.begin(), items.end(), [currentYear](const LibraryItem* item) {
        return currentYear - item->getYear() > 100;
        });
    cout << "Наличие раритетов (старше 100 лет): " << (hasRarity ? "да" : "нет") << "\n";

    auto books = collectAllBooks(branches);
    if (!books.empty()) {
        int totalPages = accumulate(books.begin(), books.end(), 0,
            [](int sum, const Book* b) { return sum + b->getPageCount(); });
        cout << "Средний объём книги: " << (static_cast<double>(totalPages) / books.size()) << " стр.\n";
    }

    // Статистика по уникальным авторам и жанрам (в алфавитном порядке благодаря std::map)
    map<string, int, less<>> authorCounts;
    map<string, int, less<>> genreCounts;
    for_each(books.begin(), books.end(), [&](const Book* b) {
        ++authorCounts[b->getAuthor()];
        ++genreCounts[b->getGenre()];
        });

    cout << "Уникальных авторов книг (" << authorCounts.size() << "): ";
    for (const auto& [author, qty] : authorCounts) {
        cout << "«" << author << "» (" << qty << ") ";
    }
    cout << "\nУникальных жанров книг (" << genreCounts.size() << "): ";
    for (const auto& [genre, qty] : genreCounts) {
        cout << "«" << genre << "» (" << qty << ") ";
    }
    cout << "\n";
}
