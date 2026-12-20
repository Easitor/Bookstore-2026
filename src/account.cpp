#include "../include/account.hpp"

AccountManager::AccountManager(LogManager& logManager) : accounts_("accounts.dat"), 
                                   userIdIndex_("userId"), logManager_(logManager) {
    if (userIdIndex_.find("root").empty()) {
        AccountRecord record{"root", "sjtu", "root", 7};
        int slot = accounts_.append(record);
        userIdIndex_.ins("root", slot);
    }
}

void AccountManager::registerAccount(const std::string& UserID, 
                                     const std::string& Password, const std::string& Username) {
    if (userIdIndex_.find(UserID).size()) 
        throw std::invalid_argument("User already exists");
    AccountRecord record{};
    std::strcpy(record.userId, UserID.c_str());
    std::strcpy(record.password, Password.c_str());
    std::strcpy(record.username, Username.c_str());
    record.privilege = 1;
    int slot = accounts_.append(record);
    userIdIndex_.ins(UserID, slot);
    logManager_.recordOperation(currentUserId(), currentPrivilege(), "register", UserID);
}

void AccountManager::login(const std::string& UserID, const std::string& Password) {
    auto slots = userIdIndex_.find(UserID);
    if (slots.empty()) 
        throw std::invalid_argument("User not found");
    AccountRecord account;
    accounts_.read(slots[0], account);

    if (Password.empty()) {
        if (currentPrivilege() <= account.privilege)
            throw std::invalid_argument("Insufficient privilege");
    }
    else {
        if (Password != account.password)
            throw std::invalid_argument("Wrong password");
    }
    logManager_.recordOperation(currentUserId(), currentPrivilege(), "su", UserID);
    sessions_.push_back({UserID, account.privilege, -1});
}

void AccountManager::logout() {
    if (sessions_.empty()) 
        throw std::invalid_argument("Not logged in");
    logManager_.recordOperation(currentUserId(), currentPrivilege(), "logout", sessions_.back().userId);
    sessions_.pop_back();
}

void AccountManager::changePassword(const std::string& UserID, 
                                    const std::string& CurrentPassword, const std::string& NewPassword) {
    if (currentPrivilege() < 1)
        throw std::invalid_argument("Not logged in");
    auto slots = userIdIndex_.find(UserID);
    if (slots.empty()) 
        throw std::invalid_argument("User not found");
    int slot = slots[0];
    AccountRecord record{};
    accounts_.read(slot, record);
    if (CurrentPassword.empty()) {
        if (currentPrivilege() != 7)
            throw std::invalid_argument("Insufficient privilege");
    }
    else if (record.password != CurrentPassword) 
        throw std::invalid_argument("Wrong password");
    std::strcpy(record.password, NewPassword.c_str());
    accounts_.write(slot, record);
    logManager_.recordOperation(currentUserId(), currentPrivilege(), "passwd", UserID);
}

void AccountManager::deleteAccount(const std::string& UserID) {
    if (currentPrivilege() < 7) 
        throw std::invalid_argument("Insufficient privilege");
    auto slots = userIdIndex_.find(UserID);
    if (slots.empty()) 
        throw std::invalid_argument("User not found");

    for (const auto& session : sessions_) {
        if (session.userId == UserID)
            throw std::invalid_argument("User is logged in");
    }
    userIdIndex_.del(UserID, slots[0]);
    logManager_.recordOperation(currentUserId(), currentPrivilege(), "delete", UserID);
}

void AccountManager::addAccount(const std::string& UserID, const std::string& Password, 
                                int Privilege, const std::string& Username) {
    if (currentPrivilege() <= Privilege || currentPrivilege() < 3) 
        throw std::invalid_argument("Insufficient privilege");
    auto slots = userIdIndex_.find(UserID);
    if (!slots.empty()) 
        throw std::invalid_argument("User already exists");
    AccountRecord record{};
    std::strcpy(record.userId, UserID.c_str());
    std::strcpy(record.password, Password.c_str());
    std::strcpy(record.username, Username.c_str());
    record.privilege = Privilege;
    int slot = accounts_.append(record);
    userIdIndex_.ins(UserID, slot);
    logManager_.recordOperation(currentUserId(), currentPrivilege(), "useradd", UserID);
}

int AccountManager::currentPrivilege() const {
    return sessions_.empty() ? 0 : sessions_.back().privilege;
}

int AccountManager::selectedBookSlot() const {
    if (sessions_.empty()) return -1;
    return sessions_.back().selectedBookSlot;
}

void AccountManager::selectBook(int slot) {
    if (sessions_.empty()) return;
    sessions_.back().selectedBookSlot = slot;
}

std::string AccountManager::currentUserId() const {
    return sessions_.empty() ? "" : sessions_.back().userId;
}