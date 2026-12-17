#include "DataStorage.h"
#include "Book.h"
#include "Newspaper.h"
#include "Magazine.h"
#include "InvalidDataException.h"
#include "DuplicateException.h"
#include "LimitExceededException.h"
#include "FileOpenException.h"
#include "FileIOException.h"
#include "FileFormatException.h"
#include <algorithm>
#include <charconv>
#include <format>
#include <fstream>
#include <numeric>
#include <sstream>
#include <vector>

using namespace std;

namespace {
    const char SEPARATOR = ';';
    const string FILE_HEADER = "LIBRARY_DATA";
    const int FORMAT_VERSION = 1;

    void checkText(const string& text, const string& fieldName) {
        const string forbidden = string(1, SEPARATOR) + "\n\r";
        bool bad = text.find_first_of(forbidden) != string::npos;
        if (bad) {
            throw InvalidDataException(format(R"(в поле "{}" нельзя использовать ';' и перевод строки: "{}")", fieldName, text));
        }
    }

    void checkItemText(const LibraryItem& item) {
        checkText(item.getTitle(), "название");
        if (const auto* book = dynamic_cast<const Book*>(&item)) {
            checkText(book->getAuthor(), "автор");
            checkText(book->getGenre(), "жанр");
        }
        else if (const auto* paper = dynamic_cast<const Newspaper*>(&item)) {
            checkText(paper->getPublisher(), "издатель");
        }
        else if (const auto* mag = dynamic_cast<const Magazine*>(&item)) {
            checkText(mag->getTopic(), "тематика");
            checkText(mag->getTargetAudience(), "аудитория");
        }
    }

    void checkBranch(const Branch& branch) {
        checkText(branch.getName(), "название филиала");
        for (const auto& item : branch) {
            checkItemText(*item);
        }
    }

    void checkAllText(const vector<unique_ptr<Branch>>& branches) {
        for (const auto& branch : branches) {
            checkBranch(*branch);
        }
    }

    void writeHeader(ostream& out) {
        out << FILE_HEADER << ';' << FORMAT_VERSION << '\n';
    }

    void writeBranches(ostream& out, const vector<unique_ptr<Branch>>& branches) {
        out << "BRANCHES;" << branches.size() << '\n';
        for (const auto& branch : branches) {
            out << branch->getId() << ';' << branch->getName() << ';' << branch->getCapacity() << '\n';
        }
    }

    void writeItem(ostream& out, int branchId, const LibraryItem& item) {
        if (const auto* book = dynamic_cast<const Book*>(&item)) {
            out << "BOOK;" << branchId << ';' << book->getId() << ';' << book->getTitle() << ';'
                << book->getYear() << ';' << book->getAuthor() << ';' << book->getGenre() << ';'
                << book->getPageCount() << '\n';
        }
        else if (const auto* paper = dynamic_cast<const Newspaper*>(&item)) {
            out << "NEWSPAPER;" << branchId << ';' << paper->getId() << ';' << paper->getTitle() << ';'
                << paper->getYear() << ';' << paper->getIssueNumber() << ';' << paper->getCirculation() << ';'
                << paper->getPublisher() << '\n';
        }
        else if (const auto* magazine = dynamic_cast<const Magazine*>(&item)) {
            out << "MAGAZINE;" << branchId << ';' << magazine->getId() << ';' << magazine->getTitle() << ';'
                << magazine->getYear() << ';' << magazine->getTopic() << ';' << magazine->getIssueNumber() << ';'
                << magazine->getTargetAudience() << '\n';
        }
    }

    void writeBranchItems(ostream& out, const Branch& branch) {
        for (const auto& item : branch) {
            writeItem(out, branch.getId(), *item);
        }
    }

    int countItems(const vector<unique_ptr<Branch>>& branches) {
        return accumulate(branches.begin(), branches.end(), 0,
            [](int sum, const unique_ptr<Branch>& b) { return sum + b->getItemsCount(); });
    }

    void writeItems(ostream& out, const vector<unique_ptr<Branch>>& branches) {
        out << "ITEMS;" << countItems(branches) << '\n';
        for (const auto& branch : branches) {
            writeBranchItems(out, *branch);
        }
    }

    struct Reader {
        ifstream& file;
        int lineNumber = 0;
    };

    string readLine(Reader& reader) {
        string line;
        if (!getline(reader.file, line)) {
            if (reader.file.eof()) {
                throw FileFormatException(reader.lineNumber + 1, "неожиданный конец файла");
            }
            throw FileIOException(format("сбой при чтении файла (строка {})", reader.lineNumber + 1));
        }
        ++reader.lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        return line;
    }

    vector<string> splitFields(const string& line) {
        vector<string> fields;
        istringstream stream(line);
        string field;
        while (getline(stream, field, SEPARATOR)) {
            fields.push_back(field);
        }
        if (!line.empty() && line.back() == SEPARATOR) {
            fields.emplace_back("");
        }
        return fields;
    }

    vector<string> readFields(Reader& reader) {
        return splitFields(readLine(reader));
    }

    void expectFieldCount(const Reader& reader, const vector<string>& fields, size_t expected, const string& what) {
        if (fields.size() != expected) {
            throw FileFormatException(reader.lineNumber,
                format("запись {}: ожидалось полей {}, найдено {}", what, expected, fields.size()));
        }
    }

    int toInt(const Reader& reader, const string& text, const string& fieldName) {
        int value = 0;
        const char* begin = text.data();
        const char* end = begin + text.size();
        auto [pos, error] = from_chars(begin, end, value);
        if (error != errc() || pos != end) {
            throw FileFormatException(reader.lineNumber,
                format(R"(поле "{}" должно быть числом, а не "{}")", fieldName, text));
        }
        return value;
    }

    int toPositive(const Reader& reader, const string& text, const string& fieldName) {
        int value = toInt(reader, text, fieldName);
        if (value <= 0) {
            throw FileFormatException(reader.lineNumber, format("поле \"{}\" должно быть больше 0", fieldName));
        }
        return value;
    }

    string toText(const Reader& reader, const string& text, const string& fieldName) {
        if (text.empty()) {
            throw FileFormatException(reader.lineNumber, format("поле \"{}\" не может быть пустым", fieldName));
        }
        return text;
    }

    string toAudience(const Reader& reader, const string& text) {
        if (const auto& audiences = Magazine::getAudiences();
            find(audiences.begin(), audiences.end(), text) == audiences.end()) {
            throw FileFormatException(reader.lineNumber,
                format("целевая аудитория \"{}\" недопустима (дети, подростки, взрослые, пенсионеры)", text));
        }
        return text;
    }

    int readSectionCount(Reader& reader, const string& sectionName) {
        auto fields = readFields(reader);
        if (fields.size() != 2 || fields[0] != sectionName) {
            throw FileFormatException(reader.lineNumber, format("ожидалась строка вида \"{};N\"", sectionName));
        }
        int count = toInt(reader, fields[1], "количество записей");
        if (count < 0) {
            throw FileFormatException(reader.lineNumber, "количество записей не может быть отрицательным");
        }
        return count;
    }

    void readHeader(Reader& reader) {
        auto fields = readFields(reader);
        if (fields.size() != 2 || fields[0] != FILE_HEADER) {
            throw FileFormatException(reader.lineNumber, "это не файл данных библиотеки (нет заголовка LIBRARY_DATA)");
        }
        int version = toInt(reader, fields[1], "версия формата");
        if (version != FORMAT_VERSION) {
            throw FileFormatException(reader.lineNumber, format("неподдерживаемая версия формата: {}", version));
        }
    }

    Branch* findBranch(const vector<unique_ptr<Branch>>& branches, int id) {
        auto it = find_if(branches.begin(), branches.end(), [id](const unique_ptr<Branch>& b) {
            return b->getId() == id;
            });
        return it != branches.end() ? it->get() : nullptr;
    }

    bool itemIdExists(const vector<unique_ptr<Branch>>& branches, int id) {
        return any_of(branches.begin(), branches.end(), [id](const unique_ptr<Branch>& b) {
            return b->findItemById(id) != nullptr;
            });
    }

    void readBranch(Reader& reader, vector<unique_ptr<Branch>>& loaded) {
        auto fields = readFields(reader);
        expectFieldCount(reader, fields, 3, "филиала");
        int id = toPositive(reader, fields[0], "ID филиала");
        string name = toText(reader, fields[1], "название филиала");
        int capacity = toPositive(reader, fields[2], "вместимость");
        if (findBranch(loaded, id) != nullptr) {
            throw FileFormatException(reader.lineNumber, format("филиал с ID {} уже есть в файле", id));
        }
        loaded.push_back(make_unique<Branch>(id, name, capacity));
    }

    void readBranches(Reader& reader, vector<unique_ptr<Branch>>& loaded) {
        int count = readSectionCount(reader, "BRANCHES");
        for (int i = 0; i < count; ++i) readBranch(reader, loaded);
    }

    Branch& readTargetBranch(const Reader& reader, const vector<unique_ptr<Branch>>& loaded, const vector<string>& fields) {
        int branchId = toPositive(reader, fields[1], "ID филиала");
        Branch* branch = findBranch(loaded, branchId);
        if (branch == nullptr) {
            throw FileFormatException(reader.lineNumber,
                format("филиал с ID {} не найден, связь издания не восстановить", branchId));
        }
        return *branch;
    }

    int readItemId(const Reader& reader, const vector<unique_ptr<Branch>>& loaded, const vector<string>& fields) {
        int id = toPositive(reader, fields[2], "ID издания");
        if (itemIdExists(loaded, id)) {
            throw FileFormatException(reader.lineNumber, format("издание с ID {} уже есть в сети", id));
        }
        return id;
    }

    void parseBook(const Reader& reader, const vector<string>& fields, vector<unique_ptr<Branch>>& loaded) {
        expectFieldCount(reader, fields, 8, "книги");
        Branch& branch = readTargetBranch(reader, loaded, fields);
        int id = readItemId(reader, loaded, fields);
        string title = toText(reader, fields[3], "название");
        int year = toPositive(reader, fields[4], "год издания");
        string author = toText(reader, fields[5], "автор");
        string genre = toText(reader, fields[6], "жанр");
        int pages = toPositive(reader, fields[7], "количество страниц");
        branch += Book(id, title, year, author, genre, pages);
    }

    void parseNewspaper(const Reader& reader, const vector<string>& fields, vector<unique_ptr<Branch>>& loaded) {
        expectFieldCount(reader, fields, 8, "газеты");
        Branch& branch = readTargetBranch(reader, loaded, fields);
        int id = readItemId(reader, loaded, fields);
        string title = toText(reader, fields[3], "название");
        int year = toPositive(reader, fields[4], "год издания");
        int issue = toPositive(reader, fields[5], "номер выпуска");
        int circulation = toPositive(reader, fields[6], "тираж");
        string publisher = toText(reader, fields[7], "издатель");
        branch += Newspaper(id, title, year, issue, circulation, publisher);
    }

    void parseMagazine(const Reader& reader, const vector<string>& fields, vector<unique_ptr<Branch>>& loaded) {
        expectFieldCount(reader, fields, 8, "журнала");
        Branch& branch = readTargetBranch(reader, loaded, fields);
        int id = readItemId(reader, loaded, fields);
        string title = toText(reader, fields[3], "название");
        int year = toPositive(reader, fields[4], "год издания");
        string topic = toText(reader, fields[5], "тематика");
        int issue = toPositive(reader, fields[6], "номер выпуска");
        string audience = toAudience(reader, fields[7]);
        branch += Magazine(id, title, year, topic, issue, audience);
    }

    void readItem(Reader& reader, vector<unique_ptr<Branch>>& loaded) {
        auto fields = readFields(reader);
        if (fields.empty()) {
            throw FileFormatException(reader.lineNumber, "пустая строка вместо записи об издании");
        }
        const string& type = fields[0];
        if (type == "BOOK") parseBook(reader, fields, loaded);
        else if (type == "NEWSPAPER") parseNewspaper(reader, fields, loaded);
        else if (type == "MAGAZINE") parseMagazine(reader, fields, loaded);
        else throw FileFormatException(reader.lineNumber, format("неизвестный тип записи \"{}\"", type));
    }

    void readItems(Reader& reader, vector<unique_ptr<Branch>>& loaded) {
        int count = readSectionCount(reader, "ITEMS");
        for (int i = 0; i < count; ++i) readItem(reader, loaded);
    }

    void checkNoExtraData(Reader& reader) {
        string line;
        while (getline(reader.file, line)) {
            ++reader.lineNumber;
            if (!line.empty() && line != "\r") {
                throw FileFormatException(reader.lineNumber, "лишние данные после последней записи");
            }
        }
        if (reader.file.bad()) {
            throw FileIOException("сбой при чтении файла");
        }
    }
}

void DataStorage::save(const vector<unique_ptr<Branch>>& branches, const string& fileName) {
    checkAllText(branches);

    ofstream file(fileName);
    if (!file) {
        throw FileOpenException(format("не удалось открыть файл \"{}\" для записи", fileName));
    }
    writeHeader(file);
    writeBranches(file, branches);
    writeItems(file, branches);

    file.close();
    if (!file) {
        throw FileIOException(format("сбой при записи в файл \"{}\"", fileName));
    }
}

void DataStorage::load(vector<unique_ptr<Branch>>& branches, const string& fileName) {
    ifstream file(fileName);
    if (!file) {
        throw FileOpenException(format("не удалось открыть файл \"{}\" для чтения", fileName));
    }

    Reader reader{ file };
    vector<unique_ptr<Branch>> loaded;
    try {
        readHeader(reader);
        readBranches(reader, loaded);
        readItems(reader, loaded);
        checkNoExtraData(reader);
    }
    catch (const DuplicateException& e) {
        throw FileFormatException(reader.lineNumber, e.what());
    }
    catch (const LimitExceededException& e) {
        throw FileFormatException(reader.lineNumber, e.what());
    }
    catch (const InvalidDataException& e) {
        throw FileFormatException(reader.lineNumber, e.what());
    }

    branches.swap(loaded);
}
