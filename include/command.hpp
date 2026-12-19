#ifndef COMMAND_HPP
#define COMMAND_HPP

#include <string>
#include <vector>
#include "account.hpp"
#include "book.hpp"
#include "log.hpp"

class CommandProcessor {
private:
    AccountManager accountManager_;
    BookManager bookManager_;

    std::vector<std::string> tokenize(const std::string& line);
    bool validUserIdOrPassword(const std::string& s);
    bool validUsername(const std::string& s);
    bool validPrivilege(const std::string& s);
    bool validISBN(const std::string& s);
    bool validBooknameOrAuthorOrKeyword(const std::string& s);

public:
    bool execute(const std::string& line);
};

#endif