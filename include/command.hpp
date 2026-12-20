#ifndef COMMAND_HPP
#define COMMAND_HPP

#include <string>
#include <vector>
#include "account.hpp"
#include "book.hpp"
#include "log.hpp"

class CommandProcessor {
private:
    LogManager logManager_;
    AccountManager accountManager_{logManager_};
    BookManager bookManager_{accountManager_, logManager_};

    std::vector<std::string> tokenize(const std::string& line);
    bool validUserIdOrPassword(const std::string& s);
    bool validUsername(const std::string& s);
    bool validPrivilege(const std::string& s);
    bool validISBN(const std::string& s);
    bool validBooknameOrAuthorOrKeyword(const std::string& s);
    int IntegerProcessor(const std::string& s);
    double AmountProcessor(const std::string& s);
    std::pair<std::string, std::string> ArgumentProcessor(const std::string &s);

public:
    bool execute(const std::string& line);
};

#endif