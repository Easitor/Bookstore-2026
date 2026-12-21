#include "../include/log.hpp"
#include <iostream>
#include <iomanip>

LogManager::LogManager() : transactions_("transactions"), operations_("operations") {

}

void LogManager::recordTransaction(const TransactionRecord& record) {
    transactions_.append(record);
}

void LogManager::recordOperation(const std::string& actorId, int privilege,
                                 const std::string& type, const std::string& target) {
    OperationLog record{};
    std::strcpy(record.actorId, actorId.c_str());
    std::strcpy(record.operationType, type.c_str());
    std::strcpy(record.target, target.c_str());
    record.actorPrivilege = privilege;
    operations_.append(record);
}

void LogManager::showFinance(int count) {
    if (count == 0) {
        std::cout << '\n';
        return;
    }

    int total = transactions_.size();
    if (count > total)
        throw std::invalid_argument("Count exceeds transaction history");

    int start = (count == -1 ? 0 : total - count);
    double income = 0.00, expenditure = 0.00;

    std::cout << std::fixed << std::setprecision(2);
    for (int i = start; i < total; i++) {
        TransactionRecord record{};
        transactions_.read(i, record);
        if (std::strcmp(record.type, "buy") == 0)
            income += record.amount;
        else expenditure += record.amount;
    }
    std::cout << "+ " << income << " - " << expenditure << '\n';
}

void LogManager::reportFinance() {
    int total = transactions_.size();
    double income = 0.0, expenditure = 0.0;

    std::cout << "========================== Finance Report ==========================\n";
    std::cout << std::fixed << std::setprecision(2);

    std::cout << std::left
              << std::setw(5) << "No."
              << std::setw(15) << "Type"
              << std::setw(25) << "ISBN"
              << std::right
              << std::setw(10) << "Quantity"
              << std::setw(15) << "Amount" << '\n';

    for (int i = 0; i < 70; i++) std::cout << '-';
    std::cout << '\n';

    for (int i = 0; i < total; i++) {
        TransactionRecord record{};
        transactions_.read(i, record);

        std::cout << std::left
                  << std::setw(5) << i + 1
                  << std::setw(15) << record.type
                  << std::setw(25) << record.isbn
                  << std::right
                  << std::setw(10) << record.quantity
                  << std::setw(15) << record.amount << '\n';

        if (std::strcmp(record.type, "buy") == 0) income += record.amount;
        else expenditure += record.amount;
    }

    for (int i = 0; i < 70; i++) std::cout << '-';
    std::cout << '\n';

    std::cout << "Total Income:      " << income << '\n';
    std::cout << "Total Expenditure: " << expenditure << '\n';
    std::cout << "Net Profit:        " << income - expenditure << '\n';
    std::cout << "====================================================================\n";
}

void LogManager::reportEmployee() {
    int total = operations_.size();
    int count = 0;

    std::cout << "======================== Employee Report ========================\n";

    std::cout << std::left
              << std::setw(5) << "No."
              << std::setw(35) << "Employee"
              << std::setw(25) << "Operation"
              << "Target\n";

    for (int i = 0; i < 75; i++) std::cout << '-';
    std::cout << '\n';

    for (int i = 0; i < total; i++) {
        OperationLog record{};
        operations_.read(i, record);

        if (record.actorPrivilege != 3) continue;

        std::cout << std::left
                  << std::setw(5) << ++count
                  << std::setw(35) << record.actorId
                  << std::setw(25) << record.operationType
                  << record.target << '\n';
    }

    for (int i = 0; i < 75; i++) std::cout << '-';
    std::cout << '\n';

    std::cout << "Total Operations: " << count << '\n';
    std::cout << "=================================================================\n";
}

void LogManager::showLog() {
    std::cout << "========================== Operation Log ==========================\n";
    
    std::cout << std::left
              << std::setw(5) << "No."
              << std::setw(35) << "Actor"
              << std::setw(15) << "Privilege"
              << std::setw(25) << "Operation"
              << "Target\n";

    for (int i = 0; i < 90; i++) std::cout << '-';
    std::cout << '\n';

    int total = operations_.size();

    for (int i = 0; i < total; i++) {
        OperationLog record{};
        operations_.read(i, record);

        std::cout << std::left
                  << std::setw(5) << i + 1
                  << std::setw(35) << (record.actorId[0] == '\0' ? "Guest" : record.actorId)
                  << std::setw(15) << record.actorPrivilege
                  << std::setw(25) << record.operationType
                  << record.target << '\n';
    }

    for (int i = 0; i < 90; i++) std::cout << '-';
    std::cout << '\n';
    reportFinance();
}
