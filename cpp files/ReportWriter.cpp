#include "ReportWriter.h"
#include "DateTime.h"
#include "FileOpenException.h"
#include "FileIOException.h"
#include <algorithm>
#include <format>
#include <fstream>
using namespace std;

namespace {
    void writeTitle(ostream& out) {
        out << "ОТЧЁТ СЕТИ БИБЛИОТЕК\n";
        out << "Дата формирования: " << currentDateTime() << "\n\n";
    }

    void writeSummary(ostream& out, const vector<unique_ptr<Branch>>& branches) {
        int books = 0;
        int newspapers = 0;
        int magazines = 0;
        for_each(branches.begin(), branches.end(), [&](const unique_ptr<Branch>& branch) {
            books += branch->countByType("Книга");
            newspapers += branch->countByType("Газета");
            magazines += branch->countByType("Журнал");
            });
        out << "=== СВОДКА ===\n";
        out << "Филиалов: " << branches.size() << "\n";
        out << "Изданий всего: " << books + newspapers + magazines
            << " (книг: " << books << ", газет: " << newspapers << ", журналов: " << magazines << ")\n";
    }

    void writeItemLine(ostream& out, int number, const LibraryItem& item) {
        out << number << ". [" << item.getType() << "] ID " << item.getId()
            << ": «" << item.getTitle() << "», " << item.getYear() << "\n";
    }

    void writeBranch(ostream& out, const Branch& branch) {
        out << "\n=== «" << branch.getName() << "» (изданий: " << branch.getItemsCount()
            << " из " << branch.getCapacity() << ") ===\n";
        if (branch.getItemsCount() == 0) {
            out << "В филиале нет изданий.\n";
            return;
        }
        int number = 1;
        for_each(branch.begin(), branch.end(), [&](const unique_ptr<LibraryItem>& item) {
            writeItemLine(out, number, *item);
            ++number;
            });
    }
}

void ReportWriter::write(const vector<unique_ptr<Branch>>& branches, const string& fileName) {
    ofstream file(fileName);
    if (!file) {
        throw FileOpenException(format("не удалось открыть файл \"{}\" для записи", fileName));
    }
    writeTitle(file);
    writeSummary(file, branches);
    for_each(branches.begin(), branches.end(), [&file](const unique_ptr<Branch>& branch) {
        writeBranch(file, *branch);
        });

    file.close();
    if (!file) {
        throw FileIOException(format("сбой при записи в файл \"{}\"", fileName));
    }
}
