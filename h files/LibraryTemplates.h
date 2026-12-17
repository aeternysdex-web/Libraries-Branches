#pragma once
#include <algorithm>
#include <iterator>
#include <vector>

// Достаёт из любого контейнера (например, list внутри Branch) объекты только нужного типа (Book, Newspaper или Magazine)
template <typename Derived, typename Container>
std::vector<const Derived*> collectByType(const Container& items) {
    std::vector<const Derived*> result;
    std::for_each(items.begin(), items.end(), [&result](const auto& ptr) {
        if (const auto* typed = dynamic_cast<const Derived*>(ptr.get())) {
            result.push_back(typed);
        }
        });
    return result;
}

// Отбирает из вектора указателей те, которые подходят под условие pred (через std::copy_if)
template <typename T, typename Predicate>
std::vector<const T*> filterPointers(const std::vector<const T*>& source, Predicate pred) {
    std::vector<const T*> result;
    std::copy_if(source.begin(), source.end(), std::back_inserter(result), pred);
    return result;
}