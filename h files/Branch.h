#pragma once
#include <concepts>
#include <iostream>
#include <list>
#include <memory>
#include <string>
#include <string_view>
#include "LibraryItem.h"

class Branch {
private:
    int id;
    std::string name;
    int capacity;

    std::list<std::unique_ptr<LibraryItem>> items;

    void printLine(const LibraryItem& item) const;

public:
    Branch(int branchId, const std::string& branchName, int branchCapacity);

    void addItem(std::unique_ptr<LibraryItem> item);

    template <std::derived_from<LibraryItem> T>
    Branch& operator+=(const T& item) {
        addItem(std::make_unique<T>(item));
        return *this;
    }

    Branch& operator-=(int itemId);

    LibraryItem* findItemById(int itemId);
    const LibraryItem* findItemById(int itemId) const;

    bool isFull() const;
    int getId() const;
    std::string getName() const;
    int getCapacity() const;
    int getItemsCount() const;
    int countByType(std::string_view type) const;

    const std::list<std::unique_ptr<LibraryItem>>& getItems() const;
    auto begin() const { return items.begin(); }
    auto end() const { return items.end(); }

    void printCatalog() const;
    int printItemsUpToYear(int year) const;
    int printItemsAfterYear(int year) const;
    void printLoanTerms() const;

    friend std::ostream& operator<<(std::ostream& out, const Branch& branch) {
        out << branch.name << " (изданий: " << branch.getItemsCount()
            << "/" << branch.capacity << ")";
        return out;
    }
};
