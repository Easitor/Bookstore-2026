#ifndef ACCOUNT_HPP
#define ACCOUNT_HPP
#include <string>
#include <vector>
#include "record_file.hpp"
#include "disk_index.hpp"
#include "log.hpp"

struct AccountRecord {
    char userId[31]{};
    char password[31]{};
    char username[31]{};
    int privilege = 0;
};

struct Session {
    std::string userId;
    int privilege;
    int selectedBookSlot = -1;
};

class AccountManager {
private:
    RecordFile<AccountRecord> accounts_;
    DiskIndex userIdIndex_;
    std::vector<Session> sessions_;
    LogManager &logManager_;

public:
    explicit AccountManager(LogManager& logManager);
    void registerAccount(const std::string& UserID, const std::string& Password, const std::string& Username);
    void login(const std::string& UserID, const std::string& Password = "");
    void logout();
    void changePassword(const std::string& UserID, const std::string& CurrentPassword, const std::string& NewPassword);
    void deleteAccount(const std::string& UserID);    
    void addAccount(const std::string& UserID, const std::string& Password, int Privilege, const std::string& Username);
    int currentPrivilege() const;
    int selectedBookSlot() const;
    void selectBook(int slot);
    std::string currentUserId() const;
};

#endif