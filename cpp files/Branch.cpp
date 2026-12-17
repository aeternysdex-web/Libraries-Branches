#include "Branch.h"
#include "InvalidDataException.h"
#include "LimitExceededException.h"
#include "DuplicateException.h"
#include "ObjectNotFoundException.h"
#include "InvalidOperationException.h"
#include <algorithm>
#include <format>
#include <iostream>
using namespace std;

Branch::Branch(int branchId, const string& branchName, int branchCapacity)
    : id(branchId), name(branchName), capacity(branchCapacity) {
    if (branchName.empty()) throw InvalidDataException("название филиала не может быть пустым");
    if (branchCapacity <= 0) throw InvalidDataException("вместимость филиала должна быть больше 0");
}

void Branch::printLine(const LibraryItem& item) const {
    cout << "  [" << item.getType() << "] ID " << item.getId() << ": \""
        << item.getTitle() << "\", " << item.getYear() << " г.\n";
}

void Branch::addItem(unique_ptr<LibraryItem> item) {
    if (!item) {
        throw InvalidDataException("пустое издание не может быть добавлено");
    }
    if (isFull()) {
        throw LimitExceededException(format("филиал \"{}\" переполнен ({}/{})", name, getItemsCount(), capacity));
    }
    if (findItemById(item->getId()) != nullptr) {
        throw DuplicateException(format("издание с ID {} уже есть в филиале \"{}\"", item->getId(), name));
    }

    // Вставляем в конец своей категории: Книги (0) -> Газеты (1) -> Журналы (2)
    auto getTypeOrder = [](string_view type) {
        if (type == "Книга") return 0;
        if (type == "Газета") return 1;
        return 2;
        };
    int newOrder = getTypeOrder(item->getType());
    auto pos = find_if(items.begin(), items.end(), [&](const unique_ptr<LibraryItem>& existing) {
        return getTypeOrder(existing->getType()) > newOrder;
        });
    items.insert(pos, std::move(item));
}

Branch& Branch::operator-=(int itemId) {
    if (items.empty()) {
        throw InvalidOperationException(format("нельзя удалить издание: филиал \"{}\" пуст", name));
    }
    auto it = find_if(items.begin(), items.end(), [itemId](const unique_ptr<LibraryItem>& item) {
        return item->getId() == itemId;
        });
    if (it == items.end()) {
        throw ObjectNotFoundException(format("издание с ID {} не найдено в филиале \"{}\"", itemId, name));
    }
    cout << "Удалено: [" << (*it)->getType() << "] \"" << (*it)->getTitle()
        << "\" из филиала \"" << name << "\".\n";
    items.erase(it);
    return *this;
}

LibraryItem* Branch::findItemById(int itemId) {
    auto it = find_if(items.begin(), items.end(), [itemId](const unique_ptr<LibraryItem>& item) {
        return item->getId() == itemId;
        });
    return it != items.end() ? it->get() : nullptr;
}

const LibraryItem* Branch::findItemById(int itemId) const {
    auto it = find_if(items.begin(), items.end(), [itemId](const unique_ptr<LibraryItem>& item) {
        return item->getId() == itemId;
        });
    return it != items.end() ? it->get() : nullptr;
}

bool Branch::isFull() const { return getItemsCount() >= capacity; }
int Branch::getId() const { return id; }
string Branch::getName() const { return name; }
int Branch::getCapacity() const { return capacity; }
int Branch::getItemsCount() const { return static_cast<int>(items.size()); }

int Branch::countByType(string_view type) const {
    return static_cast<int>(count_if(items.begin(), items.end(), [type](const unique_ptr<LibraryItem>& item) {
        return item->getType() == type;
        }));
}

const list<unique_ptr<LibraryItem>>& Branch::getItems() const { return items; }

void Branch::printCatalog() const {
    cout << "=== Филиал \"" << name << "\" (изданий: " << getItemsCount()
        << "/" << capacity << ") ===\n";
    if (items.empty()) {
        cout << "  В филиале нет изданий.\n";
        return;
    }
    for_each(items.begin(), items.end(), [this](const unique_ptr<LibraryItem>& item) {
        printLine(*item);
        });
}

int Branch::printItemsUpToYear(int year) const {
    int count = 0;
    for_each(items.begin(), items.end(), [&](const unique_ptr<LibraryItem>& item) {
        if (item->getYear() <= year) {
            cout << name << ":";
            printLine(*item);
            ++count;
        }
        });
    return count;
}

int Branch::printItemsAfterYear(int year) const {
    int count = 0;
    for_each(items.begin(), items.end(), [&](const unique_ptr<LibraryItem>& item) {
        if (item->getYear() > year) {
            cout << name << ":";
            printLine(*item);
            ++count;
        }
        });
    return count;
}

void Branch::printLoanTerms() const {
    for_each(items.begin(), items.end(), [this](const unique_ptr<LibraryItem>& item) {
        cout << name << ": [" << item->getType() << "] \"" << item->getTitle()
            << "\" - срок выдачи " << item->getLoanDays() << " дн.\n";
        });
}
