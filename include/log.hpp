#ifndef LOG_HPP
#define LOG_HPP
#include "disk_index.hpp"
#include "record_file.hpp"

struct TransactionRecord {
    // type、isbn、quantity、amount
    char type[21]{}; // buy import 
    char isbn[21]{};
    int quantity = 0;
    double amount = 0.0; 
};

struct OperationLog {
    // actorId、operationType、target
    char actorId[31]{};
    char operationType[21]{};
    char target[31]{};
    int actorPrivilege = 0;
};

class LogManager {
private:
    RecordFile<TransactionRecord> transactions_;
    RecordFile<OperationLog> operations_;

public:
    LogManager();

    void recordTransaction(const TransactionRecord& record);
    void recordOperation(const std::string& actorId, int privilege,
                         const std::string& type, const std::string& target);

    void showFinance(int count = -1);
    void reportFinance();
    void reportEmployee();
    void showLog();
};

#endif