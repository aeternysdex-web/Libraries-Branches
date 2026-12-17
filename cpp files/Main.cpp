#include <algorithm>
#include <format>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>
#include "Book.h"
#include "Branch.h"
#include "DataStorage.h"
#include "DuplicateException.h"
#include "FileFormatException.h"
#include "FileIOException.h"
#include "FileOpenException.h"
#include "InvalidDataException.h"
#include "InvalidOperationException.h"
#include "LibraryAnalytics.h"
#include "LibraryException.h"
#include "LibraryItem.h"
#include "LibraryTemplates.h"
#include "LimitExceededException.h"
#include "Logger.h"
#include "Magazine.h"
#include "Newspaper.h"
#include "ObjectNotFoundException.h"
#include "OutOfRangeException.h"
#include "RelationException.h"
#include "ReportWriter.h"

using namespace std;
using BranchList = vector<unique_ptr<Branch>>;

const int CURRENT_YEAR = 2026;
const string DATA_FILE = "library_data.txt";
const string LOG_FILE = "library.log";
const string REPORT_FILE = "library_report.txt";

int readInt(const string& prompt) {
    cout << prompt;
    return readNumber(cin);
}

void printBranches(const BranchList& branches) {
    if (branches.empty()) {
        cout << "(коллекция пуста)\n";
        return;
    }
    for (size_t i = 0; i < branches.size(); ++i) {
        cout << i + 1 << ". " << *branches[i] << "\n";
    }
}

void showBranches(const BranchList& branches) {
    for_each(branches.begin(), branches.end(), [](const unique_ptr<Branch>& b) {
        b->printCatalog();
        });
}

LibraryItem* findItem(const BranchList& branches, int id) {
    for (const auto& branch : branches) {
        if (LibraryItem* item = branch->findItemById(id)) {
            return item;
        }
    }
    return nullptr;
}

Book* findBook(const BranchList& branches, int id) {
    return dynamic_cast<Book*>(findItem(branches, id));
}

Newspaper* findNewspaper(const BranchList& branches, int id) {
    return dynamic_cast<Newspaper*>(findItem(branches, id));
}

Magazine* findMagazine(const BranchList& branches, int id) {
    return dynamic_cast<Magazine*>(findItem(branches, id));
}

void printFullInfo(const BranchList& branches, int id) {
    const LibraryItem* item = findItem(branches, id);
    if (item == nullptr) {
        throw ObjectNotFoundException(format("издание с ID {} не найдено", id));
    }
    cout << "Тип: " << item->getType() << "\n" << *item;
}

void showItemInfo(const BranchList& branches) {
    showBranches(branches);
    int id = readInt("Введите ID издания: ");
    printFullInfo(branches, id);
}

void reportAdded(const LibraryItem& item, const Branch& branch, Logger& logger) {
    cout << "Добавлено: [" << item.getType() << "] \"" << item.getTitle()
        << "\" в филиал \"" << branch.getName() << "\".\n";
    logger.write("ADD_ITEM", format("{} ID {} «{}» в филиал «{}»",
        item.getType(), item.getId(), item.getTitle(), branch.getName()));
}

void addItem(const BranchList& branches, Logger& logger) {
    cout << "Что добавить? 1 - книга, 2 - газета, 3 - журнал: ";
    int type = readNumber(cin);
    if (type < 1 || type > 3) {
        throw OutOfRangeException(format("тип издания {} вне диапазона 1..3", type));
    }
    cout << "В какой филиал добавить?\n";
    printBranches(branches);
    int choice = readInt("Номер филиала: ");
    if (choice < 1 || choice > static_cast<int>(branches.size())) {
        throw OutOfRangeException(format("номер филиала {} вне диапазона 1..{}", choice, branches.size()));
    }
    Branch& branch = *branches[static_cast<size_t>(choice - 1)];

    int id = readInt("Инвентарный номер (ID): ");
    if (id <= 0) {
        throw InvalidDataException("ID должен быть больше 0");
    }
    if (findItem(branches, id) != nullptr) {
        throw DuplicateException(format("издание с ID {} уже есть в сети", id));
    }

    if (type == 1) {
        Book book(id, "", 0, "", "", 0);
        cin >> book;
        branch += book;
        reportAdded(book, branch, logger);
    }
    else if (type == 2) {
        Newspaper paper(id, "", 0, 0, 0, "");
        cin >> paper;
        branch += paper;
        reportAdded(paper, branch, logger);
    }
    else {
        Magazine magazine(id, "", 0, "", 0, "");
        cin >> magazine;
        branch += magazine;
        reportAdded(magazine, branch, logger);
    }
}

void deleteItem(const BranchList& branches, Logger& logger) {
    printBranches(branches);
    int choice = readInt("Из какого филиала удалить издание: ");
    if (choice < 1 || choice > static_cast<int>(branches.size())) {
        throw OutOfRangeException(format("номер филиала {} вне диапазона 1..{}", choice, branches.size()));
    }
    Branch& branch = *branches[static_cast<size_t>(choice - 1)];
    branch.printCatalog();
    int id = readInt("Введите ID издания для удаления: ");
    const LibraryItem* item = branch.findItemById(id);
    string description;
    if (item != nullptr) {
        description = format("{} ID {} «{}» из филиала «{}»", item->getType(), id, item->getTitle(), branch.getName());
    }
    branch -= id;
    logger.write("REMOVE_ITEM", description);
}

void showUpToYear(const BranchList& branches) {
    int year = readInt("Введите год: ");
    int total = 0;
    for (const auto& branch : branches) {
        total += branch->printItemsUpToYear(year);
    }
    if (total == 0) {
        cout << "Таких изданий нет.\n";
    }
}

void showAfterYear(const BranchList& branches) {
    int year = readInt("Введите год: ");
    int total = 0;
    for (const auto& branch : branches) {
        total += branch->printItemsAfterYear(year);
    }
    if (total == 0) {
        cout << "Таких изданий нет.\n";
    }
}

void showLoanTerms(const BranchList& branches) {
    for_each(branches.begin(), branches.end(), [](const unique_ptr<Branch>& b) {
        b->printLoanTerms();
        });
}

void useBookMethod(const BranchList& branches) {
    showBranches(branches);
    int id = readInt("Введите ID книги: ");
    const Book* book = findBook(branches, id);
    if (book == nullptr) {
        throw ObjectNotFoundException(format("книга с ID {} не найдена", id));
    }
    int pages = readInt("Сколько страниц в день читает читатель: ");
    if (book->canFinishInLoanPeriod(pages)) {
        cout << "Читатель успеет дочитать книгу за срок выдачи (" << book->getLoanDays() << " дн.).\n";
    }
    else {
        cout << "Читатель НЕ успеет дочитать книгу за срок выдачи (" << book->getLoanDays() << " дн.).\n";
    }
}

void useNewspaperMethod(const BranchList& branches) {
    showBranches(branches);
    int id = readInt("Введите ID газеты: ");
    const Newspaper* paper = findNewspaper(branches, id);
    if (paper == nullptr) {
        throw ObjectNotFoundException(format("газета с ID {} не найдена", id));
    }
    if (paper->canTakeHome(CURRENT_YEAR)) {
        cout << "Номер можно взять домой.\n";
    }
    else {
        cout << "Номер домой брать нельзя (маленький тираж и/или старше 15 лет).\n";
    }
}

void useMagazineMethod(const BranchList& branches) {
    showBranches(branches);
    int id = readInt("Введите ID журнала: ");
    const Magazine* magazine = findMagazine(branches, id);
    if (magazine == nullptr) {
        throw ObjectNotFoundException(format("журнал с ID {} не найден", id));
    }
    string audience = Magazine::chooseAudience(cin);
    if (magazine->suitableFor(audience)) {
        cout << "Журнал подходит для этой аудитории.\n";
    }
    else {
        cout << "Журнал не подходит для этой аудитории.\n";
    }
}

void useInheritedSetter(const BranchList& branches, Logger& logger) {
    cout << "Изменение названия (setTitle() объявлен в LibraryItem и работает для любого издания).\n";
    showBranches(branches);
    int id = readInt("Введите ID издания: ");
    LibraryItem* item = findItem(branches, id);
    if (item == nullptr) {
        throw ObjectNotFoundException(format("издание с ID {} не найдено", id));
    }
    cout << "Новое название: ";
    string title;
    getline(cin, title);
    string oldTitle = item->getTitle();
    item->setTitle(title);
    logger.write("RENAME_ITEM", format("ID {}: «{}» -> «{}»", id, oldTitle, title));
    cout << "\nПосле изменения:\n";
    printFullInfo(branches, id);
}

void printLossPayment(const LibraryItem& item) {
    cout << "\n" << item.getType() << " \"" << item.getTitle() << "\":\n";
    double pay = item.calculateLossCost(CURRENT_YEAR, cout);
    cout << ">>> К оплате: " << pay << " руб.\n";
}

void payForLoss(const BranchList& branches) {
    showBranches(branches);
    int id = readInt("Введите ID издания: ");
    const LibraryItem* item = findItem(branches, id);
    if (item == nullptr) {
        throw ObjectNotFoundException(format("издание с ID {} не найдено", id));
    }
    printLossPayment(*item);
}

void showBooksToFinish(const BranchList& branches) {
    int pages = readInt("Сколько страниц в день читает читатель: ");
    int total = 0;
    for (const auto& branch : branches) {
        cout << "--- " << branch->getName() << " ---\n";
        auto books = collectByType<Book>(*branch);
        auto matched = filterPointers(books, [pages](const Book* b) { return b->canFinishInLoanPeriod(pages); });
        for_each(matched.begin(), matched.end(), [](const Book* b) { cout << *b << "\n"; });
        total += static_cast<int>(matched.size());
    }
    if (total == 0) {
        cout << "Таких книг нет.\n";
    }
}

void showNewspapersToTakeHome(const BranchList& branches) {
    int total = 0;
    for (const auto& branch : branches) {
        cout << "--- " << branch->getName() << " ---\n";
        auto papers = collectByType<Newspaper>(*branch);
        auto matched = filterPointers(papers, [](const Newspaper* p) { return p->canTakeHome(CURRENT_YEAR); });
        for_each(matched.begin(), matched.end(), [](const Newspaper* p) { cout << *p << "\n"; });
        total += static_cast<int>(matched.size());
    }
    if (total == 0) {
        cout << "Таких газет нет.\n";
    }
}

void showMagazinesForAudience(const BranchList& branches) {
    string audience = Magazine::chooseAudience(cin);
    int total = 0;
    for (const auto& branch : branches) {
        cout << "--- " << branch->getName() << " ---\n";
        auto mags = collectByType<Magazine>(*branch);
        auto matched = filterPointers(mags, [&audience](const Magazine* m) { return m->suitableFor(audience); });
        for_each(matched.begin(), matched.end(), [](const Magazine* m) { cout << *m << "\n"; });
        total += static_cast<int>(matched.size());
    }
    if (total == 0) {
        cout << "Таких журналов нет.\n";
    }
}

void deleteBranch(BranchList& branches, Logger& logger) {
    printBranches(branches);
    int choice = readInt("Какой филиал удалить: ");
    if (choice < 1 || choice > static_cast<int>(branches.size())) {
        throw OutOfRangeException(format("номер филиала {} вне диапазона 1..{}", choice, branches.size()));
    }
    auto idx = static_cast<size_t>(choice - 1);
    const Branch& branch = *branches[idx];
    if (branch.getItemsCount() > 0) {
        throw RelationException(format("нельзя удалить филиал \"{}\", в нём ещё {} изданий", branch.getName(), branch.getItemsCount()));
    }
    string name = branch.getName();
    cout << "Филиал \"" << name << "\" удалён.\n";
    branches.erase(branches.begin() + static_cast<ptrdiff_t>(idx));
    logger.write("REMOVE_BRANCH", format("Филиал «{}»", name));
}

void saveState(const BranchList& branches, Logger& logger) {
    DataStorage::save(branches, DATA_FILE);
    cout << "Состояние сохранено в файл " << DATA_FILE << ".\n";
    logger.write("SAVE", "Сохранено в " + DATA_FILE);
}

void loadState(BranchList& branches, Logger& logger) {
    DataStorage::load(branches, DATA_FILE);
    cout << "Состояние загружено из файла " << DATA_FILE << ".\n";
    logger.write("LOAD", "Загружено из " + DATA_FILE);
}

void makeReport(const BranchList& branches, Logger& logger) {
    ReportWriter::write(branches, REPORT_FILE);
    cout << "Отчёт сформирован: " << REPORT_FILE << ".\n";
    logger.write("REPORT", "Отчёт записан в " + REPORT_FILE);
}

void runMultiSearch(const BranchList& branches) {
    cout << "Подстрока в названии (Enter - любая): ";
    string title;
    getline(cin, title);

    cout << "Тип (0 - любой, 1 - Книга, 2 - Газета, 3 - Журнал): ";
    int t = readNumber(cin);
    if (t < 0 || t > 3) {
        throw OutOfRangeException("тип фильтра должен быть от 0 до 3");
    }
    string typeFilter;
    if (t == 1) typeFilter = "Книга";
    else if (t == 2) typeFilter = "Газета";
    else if (t == 3) typeFilter = "Журнал";

    int minYear = readInt("Год от: ");
    int maxYear = readInt("Год до: ");
    if (minYear > maxYear) {
        throw InvalidDataException("начальный год не может быть больше конечного");
    }

    LibraryAnalytics::searchByCriteria(branches, title, typeFilter, minYear, maxYear);
}

void runSorting(const BranchList& branches) {
    cout << "Сортировать по:\n"
        << "1. Году выпуска (по возрастанию)\n"
        << "2. Году выпуска (по убыванию)\n"
        << "3. Названию (А-Я)\n"
        << "4. Стоимости утери (по убыванию)\n"
        << "5. ID (по возрастанию)\n";
    int mode = readInt("Выберите режим: ");
    if (mode < 1 || mode > 5) {
        throw OutOfRangeException("режим сортировки вне диапазона 1..5");
    }
    LibraryAnalytics::showSortedItems(branches, mode, CURRENT_YEAR);
}

void runCounts(const BranchList& branches) {
    int year = readInt("Введите опорный год для подсчёта: ");
    LibraryAnalytics::showCountsByCondition(branches, year, CURRENT_YEAR);
}

void runGrouping(const BranchList& branches) {
    LibraryAnalytics::showGroupedByType(branches);
    LibraryAnalytics::showBooksGroupedByAuthor(branches);
    LibraryAnalytics::showBooksGroupedByGenre(branches);
}

void loadOnStart(BranchList& branches, Logger& logger) {
    ifstream probe(DATA_FILE);
    if (!probe) {
        cout << "Файл данных " << DATA_FILE << " не найден, начинаем с пустых филиалов.\n";
        logger.write("AUTOLOAD", "Файл " + DATA_FILE + " не найден, первый запуск");
        return;
    }
    probe.close();
    try {
        DataStorage::load(branches, DATA_FILE);
        cout << "Данные загружены из файла " << DATA_FILE << ".\n";
        logger.write("AUTOLOAD", "Загружено из " + DATA_FILE);
    }
    catch (const LibraryException& e) {
        cout << "Не удалось загрузить данные. " << e.what() << "\n";
        cout << "Программа запущена с пустыми филиалами.\n";
        logger.write("ERROR", e.what());
    }
}

void printMenu() {
    cout << "\n========== Сеть библиотек (STL) ==========\n";
    cout << "1.  Показать филиалы и издания в них\n";
    cout << "2.  Информация об издании\n";
    cout << "3.  Добавить издание\n";
    cout << "4.  Удалить издание\n";
    cout << "5.  Издания, выпущенные в указанном году и раньше\n";
    cout << "6.  Издания, выпущенные после указанного года\n";
    cout << "7.  Сроки выдачи изданий\n";
    cout << "8.  Книга: успеет ли читатель дочитать\n";
    cout << "9.  Газета: можно ли взять домой\n";
    cout << "10. Журнал: подходит ли аудитории\n";
    cout << "11. Изменить название издания\n";
    cout << "12. Выплата за утерю издания\n";
    cout << "13. Все книги, которые читатель успеет дочитать\n";
    cout << "14. Все газеты, которые можно взять домой\n";
    cout << "15. Все журналы для выбранной аудитории\n";
    cout << "16. Удалить филиал\n";
    cout << "17. Сохранить состояние в файл\n";
    cout << "18. Загрузить состояние из файла\n";
    cout << "19. Сформировать отчёт\n";
    cout << "--- Аналитика STL ---\n";
    cout << "20. Поиск по нескольким критериям (copy_if)\n";
    cout << "21. Сортировка изданий (sort)\n";
    cout << "22. Мин/Макс характеристики (min_element/max_element)\n";
    cout << "23. Подсчёт объектов по условиям (count/count_if)\n";
    cout << "24. Группировка изданий (map)\n";
    cout << "25. Статистика и уникальные справочники (accumulate/map)\n";
    cout << "0.  Выход\n";
    cout << "==========================================\n";
}

void executeChoice(int choice, BranchList& branches, Logger& logger) {
    switch (choice) {
    case 1: showBranches(branches); break;
    case 2: showItemInfo(branches); break;
    case 3: addItem(branches, logger); break;
    case 4: deleteItem(branches, logger); break;
    case 5: showUpToYear(branches); break;
    case 6: showAfterYear(branches); break;
    case 7: showLoanTerms(branches); break;
    case 8: useBookMethod(branches); break;
    case 9: useNewspaperMethod(branches); break;
    case 10: useMagazineMethod(branches); break;
    case 11: useInheritedSetter(branches, logger); break;
    case 12: payForLoss(branches); break;
    case 13: showBooksToFinish(branches); break;
    case 14: showNewspapersToTakeHome(branches); break;
    case 15: showMagazinesForAudience(branches); break;
    case 16: deleteBranch(branches, logger); break;
    case 17: saveState(branches, logger); break;
    case 18: loadState(branches, logger); break;
    case 19: makeReport(branches, logger); break;
    case 20: runMultiSearch(branches); break;
    case 21: runSorting(branches); break;
    case 22: LibraryAnalytics::showMinMaxStats(branches, CURRENT_YEAR); break;
    case 23: runCounts(branches); break;
    case 24: runGrouping(branches); break;
    case 25: LibraryAnalytics::showStatistics(branches, CURRENT_YEAR); break;
    case 0: cout << "Завершение работы.\n"; break;
    default: cout << "Такого пункта меню нет.\n";
    }
}

void runMenuStep(BranchList& branches, Logger& logger, int& choice) {
    try {
        printMenu();
        choice = readInt("Выберите пункт меню: ");
        executeChoice(choice, branches, logger);
    }
    catch (const InvalidDataException& e) {
        cout << "Проверьте введённые данные. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const LimitExceededException& e) {
        cout << "Лимит исчерпан, освободите место или выберите другой филиал. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const DuplicateException& e) {
        cout << "Укажите другой ID. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const ObjectNotFoundException& e) {
        cout << "Посмотрите список изданий (пункт 1) и проверьте ID. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const OutOfRangeException& e) {
        cout << "Выберите значение из допустимого диапазона. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const InvalidOperationException& e) {
        cout << "Эту операцию сейчас выполнить нельзя. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const RelationException& e) {
        cout << "Сначала уберите связанные объекты. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const FileOpenException& e) {
        cout << "Проверьте имя файла и права доступа. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const FileIOException& e) {
        cout << "Проверьте свободное место на диске и права доступа. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const FileFormatException& e) {
        cout << "Файл повреждён или изменён вручную, исправьте его. " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const LibraryException& e) {
        cout << "Ошибка библиотеки: " << e.what() << "\n";
        logger.write("ERROR", e.what());
    }
    catch (const bad_alloc& e) {
        cout << "Недостаточно памяти: " << e.what() << "\n";
    }
    catch (const logic_error& e) {
        cout << "Внутренняя ошибка программы: " << e.what() << "\n";
    }
    catch (const runtime_error& e) {
        cout << "Ошибка во время выполнения: " << e.what() << "\n";
    }
    catch (...) {
        cout << "Неизвестная ошибка.\n";
    }
}

int main() {
    cout << fixed << setprecision(2);

    BranchList branches;
    branches.push_back(make_unique<Branch>(1, "Филиал №1", 10));
    branches.push_back(make_unique<Branch>(2, "Филиал №2", 10));
    branches.push_back(make_unique<Branch>(3, "Филиал №3", 10));

    Logger logger(LOG_FILE);
    logger.write("START", "Программа запущена");
    loadOnStart(branches, logger);

    int choice = -1;
    do {
        runMenuStep(branches, logger, choice);
    } while (choice != 0);

    logger.write("EXIT", "Программа завершена");
    return 0;
}
