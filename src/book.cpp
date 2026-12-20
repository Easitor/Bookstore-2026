#include "../include/book.hpp"
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <set>

std::vector<std::string> BookManager::splitKeywords(const std::string& keywords) {
    if (keywords.empty()) return {};
    std::vector<std::string> res;
    int idx = 0;
    for (int i = 0; i < keywords.size(); i++) {
        if (keywords[i] == '|') {
            res.push_back(keywords.substr(idx, i - idx));
            idx = i + 1;
        }
    }
    res.push_back(keywords.substr(idx, keywords.size() - idx));
    return res;
}

BookManager::BookManager(AccountManager& accountManager, LogManager& logManager) : books_("book.dat"), isbnIndex_("isbn"), nameIndex_("name"), authorIndex_("author"),
                                                                                   keywordIndex_("keyword"), accountManager_(accountManager), logManager_(logManager) {
}

void BookManager::show(const std::string& type, const std::string& value) {
    if (accountManager_.currentPrivilege() < 1)
        throw std::invalid_argument("Insufficient privilege");
    std::cout << std::fixed << std::setprecision(2);
    if (type == "") { // 无附加参数 输出所有图书
        auto slots = isbnIndex_.all(); // 所有槽位
        if (slots.empty()) {
            std::cout << '\n';
            return;
        }
        for (auto slot : slots) {
            BookRecord book{};
            books_.read(slot, book);
            std::cout << book.isbn << '\t' << book.name << '\t' << book.author << '\t' << 
                         book.keywords << '\t' << book.price << '\t' << book.stock << '\n';        
        }
        return;
    }
    if (value == "") 
        throw std::invalid_argument("Empty filter value");

    if (type == "ISBN") {
        auto slots = isbnIndex_.find(value);
        if (slots.empty()) {
            std::cout << '\n';
            return;
        }
        BookRecord book{};
        books_.read(slots[0], book);
        std::cout << book.isbn << '\t' << book.name << '\t' << book.author << '\t' << 
                     book.keywords << '\t' << book.price << '\t' << book.stock << '\n';
        return;
    }

    std::vector<BookRecord> res;
    if (type == "name") {
        auto slots = nameIndex_.find(value);
        if (slots.empty()) {
            std::cout << '\n';
            return;
        }
        for (auto slot : slots) {
            BookRecord book{};
            books_.read(slot, book);
            res.push_back(book);
        }
    }
    if (type == "author") {
        auto slots = authorIndex_.find(value);
        if (slots.empty()) {
            std::cout << '\n';
            return;
        }
        for (auto slot : slots) {
            BookRecord book{};
            books_.read(slot, book);
            res.push_back(book);
        }
    }
    if (type == "keyword") {
        if (value.find('|') != std::string::npos)
            throw std::invalid_argument("Expected a single keyword");
        auto slots = keywordIndex_.find(value);
        if (slots.empty()) {
            std::cout << '\n';
            return;
        }
        for (auto slot : slots) {
            BookRecord book{};
            books_.read(slot, book);
            res.push_back(book);
        }
    }
    sort(res.begin(), res.end());
    for (auto book : res) {
        std::cout << book.isbn << '\t' << book.name << '\t' << book.author << '\t' << 
                     book.keywords << '\t' << book.price << '\t' << book.stock << '\n';
    }
    logManager_.recordOperation(accountManager_.currentUserId(), 
                                accountManager_.currentPrivilege(), "show", "");
} // 参数?

void BookManager::buy(const std::string& ISBN, int quantity) {
    if (accountManager_.currentPrivilege() < 1)
        throw std::invalid_argument("Insufficient privilege");
    auto slots = isbnIndex_.find(ISBN);
    if (slots.empty()) 
        throw std::invalid_argument("Book not found");
    if (quantity <= 0) 
        throw std::invalid_argument("Quantity must be positive");
    int slot = slots[0];
    BookRecord book{};
    books_.read(slot, book);

    if (book.stock < quantity)
        throw std::invalid_argument("Insufficient stock");

    book.stock -= quantity;
    books_.write(slot, book);
    std::cout << std::fixed << std::setprecision(2) << book.price * quantity << '\n';

    TransactionRecord record{};
    std::strcpy(record.isbn, book.isbn);
    record.quantity = quantity;
    std::strcpy(record.type, "buy");
    record.amount = book.price * quantity;
    logManager_.recordTransaction(record);

    logManager_.recordOperation(accountManager_.currentUserId(), 
                                accountManager_.currentPrivilege(), "buy", ISBN);
}

void BookManager::select(const std::string& ISBN) {
    if (accountManager_.currentPrivilege() < 3)
        throw std::invalid_argument("Insufficient privilege");
    std::vector<int> slots = isbnIndex_.find(ISBN);
    int slot;
    if (slots.empty()) {
        BookRecord book{};
        std::strcpy(book.isbn, ISBN.c_str());
        slot = books_.append(book);
        isbnIndex_.ins(ISBN, slot);
    }
    else slot = slots[0];
    accountManager_.selectBook(slot);
    logManager_.recordOperation(accountManager_.currentUserId(), 
                                accountManager_.currentPrivilege(), "select", ISBN);
}

void BookManager::modify(const BookModification& changes) {
    if (accountManager_.currentPrivilege() < 3) 
        throw std::invalid_argument("Insufficient privilege");
    int slot = accountManager_.selectedBookSlot();
    if (slot == -1) 
        throw std::invalid_argument("No book selected");
    
    BookRecord book{};
    books_.read(slot, book);

    // 检查ISBN keyword
    if (changes.ISBN != "" && !isbnIndex_.find(changes.ISBN).empty()) 
        throw std::invalid_argument("ISBN already exists");
    if (changes.Keyword != "") {
        auto keywords = splitKeywords(changes.Keyword);
        std::set<std::string> st;
        for (auto word : keywords) {
            if (word == "") throw std::invalid_argument("Empty keyword");
            st.insert(word);
        }
        if (st.size() != keywords.size()) 
            throw std::invalid_argument("Duplicate keyword");
    }

    if (changes.ISBN != "") {
        isbnIndex_.del(book.isbn, slot);
        std::strcpy(book.isbn, changes.ISBN.c_str());
        isbnIndex_.ins(book.isbn, slot);
    }
    if (changes.name != "") {
        if (book.name[0] != '\0') nameIndex_.del(book.name, slot);
        std::strcpy(book.name, changes.name.c_str());
        nameIndex_.ins(book.name, slot);
    }
    if (changes.author != "") {
        if (book.author[0] != '\0') authorIndex_.del(book.author, slot);
        std::strcpy(book.author, changes.author.c_str());
        authorIndex_.ins(book.author, slot);
    }
    if (changes.Keyword != "") {
        auto old = splitKeywords(book.keywords);
        for (auto word : old) 
            keywordIndex_.del(word, slot);
        auto keywords = splitKeywords(changes.Keyword);
        for (auto word : keywords) 
            keywordIndex_.ins(word, slot);
        std::strcpy(book.keywords, changes.Keyword.c_str());
    }
    if (changes.price != -1.0) book.price = changes.price;
    books_.write(slot, book);
    logManager_.recordOperation(accountManager_.currentUserId(), 
                                accountManager_.currentPrivilege(), "modify", book.isbn);
} // 参数？

void BookManager::import(int quantity, double totalCost) {
    if (accountManager_.currentPrivilege() < 3) 
        throw std::invalid_argument("Insufficient privilege");
    int slot = accountManager_.selectedBookSlot();
    if (slot == -1) 
        throw std::invalid_argument("No book selected");
    if (quantity <= 0)
        throw std::invalid_argument("Quantity must be positive");
    if (totalCost <= 0)
        throw std::invalid_argument("Total cost must be positive");
    // 交易总额 处理交易日志！！
    BookRecord book{};
    books_.read(slot, book);
    book.stock += quantity;
    books_.write(slot, book);
    
    TransactionRecord record{};
    std::strcpy(record.isbn, book.isbn);
    record.quantity = quantity;
    std::strcpy(record.type, "import");
    record.amount = totalCost;
    logManager_.recordTransaction(record);
    logManager_.recordOperation(accountManager_.currentUserId(), 
                                accountManager_.currentPrivilege(), "import", book.isbn);
}