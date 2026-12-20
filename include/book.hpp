#ifndef BOOK_HPP
#define BOOK_HPP

#include "record_file.hpp"
#include "disk_index.hpp"
#include "account.hpp"
#include "log.hpp"

struct BookRecord {
    char isbn[21]{};
    char name[61]{};
    char author[61]{};
    char keywords[61]{};
    double price = 0;
    long long stock = 0;

    bool operator< (const BookRecord& other) const {
        return std::strcmp(isbn, other.isbn) < 0;
    }
};

struct BookModification {
    std::string ISBN = "";
    std::string name = "";
    std::string author = "";
    std::string Keyword = "";
    double price = -1.0;
};

class BookManager {
private:
    RecordFile<BookRecord> books_;

    DiskIndex isbnIndex_;
    DiskIndex nameIndex_;
    DiskIndex authorIndex_;
    DiskIndex keywordIndex_;

    AccountManager& accountManager_;
    LogManager& logManager_;
    std::vector<std::string> splitKeywords(const std::string& keywords);

public:
    explicit BookManager(AccountManager& accountManager, LogManager& logManager);
    void show(const std::string& type = "", const std::string& value = "");
    void buy(const std::string& ISBN, int quantity);
    void select(const std::string& ISBN);
    void modify(const BookModification& changes);
    void import(int quantity, double totalCost);
};

#endif