#ifndef BOOK_HPP
#define BOOK_HPP

#include "record_file.hpp"
#include "disk_index.hpp"
#include "account.hpp"

struct BookRecord {
    char isbn[21]{};
    char name[61]{};
    char author[61]{};
    char keywords[61]{};
    double price = 0;
    long long stock = 0;
};

class BookManager {
private:
    RecordFile<BookRecord> books_;

    DiskIndex isbnIndex_;
    DiskIndex nameIndex_;
    DiskIndex authorIndex_;
    DiskIndex keywordIndex_;

    AccountManager& accountManager_;

public:
    explicit BookManager(AccountManager& accountManager);
    void show(); // 参数?
    void buy(const std::string& ISBN, int quantity);
    void select(const std::string& ISBN);
    void modify(); // 参数？
    void import(int quantity, double totalCost);
};

#endif