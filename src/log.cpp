#include "../include/log.hpp"
#include <iostream>
#include <iomanip>

LogManager::LogManager() : transactions_("transactions"), operations_("operations") {

}

void LogManager::recordTransaction(const TransactionRecord& record) {
    transactions_.append(record);
}

void LogManager::recordOperation(const OperationLog& record) {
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
    
}

void LogManager::reportEmployee() {

}

void LogManager::showLog() {

}