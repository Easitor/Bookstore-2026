#include <iostream>
#include "../include/command.hpp"

bool CommandProcessor::validUserIdOrPassword(const std::string& s) {
    if (s.size() > 30) return false;
    for (int i = 0; i < s.size(); i++) {
        if (s[i] >= '0' && s[i] <= '9') continue;
        if (s[i] >= 'A' && s[i] <= 'Z') continue;
        if (s[i] >= 'a' && s[i] <= 'z') continue;
        if (s[i] == '_') continue;
        return false;
    }
    return true;
}

bool CommandProcessor::validUsername(const std::string& s) {
    if (s.size() > 30) return false;
    for (int i = 0; i < s.size(); i++) {
        if (!std::isprint(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

bool CommandProcessor::validPrivilege(const std::string& s) {
    return (s == "1" || s == "3" || s == "7");
}

bool CommandProcessor::validISBN(const std::string& s) {
    if (s.size() > 20) return false;
    for (int i = 0; i < s.size(); i++) {
        if (!std::isprint(static_cast<unsigned char>(s[i]))) return false;
    }
    return true;
}

bool CommandProcessor::validBooknameOrAuthorOrKeyword(const std::string& s) {
    if (s.size() > 60) return false;
    for (int i = 0; i < s.size(); i++) {
        if (!std::isprint(static_cast<unsigned char>(s[i]))) return false;
        if (s[i] == '"') return false;
    }
    return true;
}

std::vector<std::string> CommandProcessor::tokenize(const std::string& line) {
    std::vector<std::string> res;
    int idx = 0;
    for (int i = 0; i < line.size(); i++) {
        if (line[i] == ' ') {
            if (i > idx) 
                res.push_back(line.substr(idx, i - idx));
            idx = i + 1;
        }
    }
    if (idx < line.size()) 
        res.push_back(line.substr(idx));
    return res;
}

bool CommandProcessor::execute(const std::string& line) {
    std::vector<std::string> tokens = tokenize(line);
    
    if (tokens.empty()) return true; // 空行继续

    std::string op = tokens[0];
    try {
        if (op == "exit" || op == "quit") {
            if (tokens.size() == 1) return false;
            throw std::invalid_argument("Invalid argument count");
        }
        else if (op == "su") {
            if (tokens.size() != 2 && tokens.size() != 3) 
                throw std::invalid_argument("Invalid argument count");

            if (!validUserIdOrPassword(tokens[1])) 
                throw std::invalid_argument("Invalid argument format");
            
            if (tokens.size() == 3) {
                if (!validUserIdOrPassword(tokens[2]))
                    throw std::invalid_argument("Invalid argument format");
                accountManager_.login(tokens[1], tokens[2]);
            }
            else accountManager_.login(tokens[1]);
        }
        else if (op == "logout") {
            if (tokens.size() != 1) throw std::invalid_argument("Invalid argument count");
            accountManager_.logout();
        }
        else if (op == "register") {
            if (tokens.size() != 4) throw std::invalid_argument("Invalid argument count");
            if (!validUserIdOrPassword(tokens[1]) || !validUserIdOrPassword(tokens[2])) 
                throw std::invalid_argument("Invalid argument format");
            if (!validUsername(tokens[3]))
                throw std::invalid_argument("Invalid argument format");
            accountManager_.registerAccount(tokens[1], tokens[2], tokens[3]);
        }
        else if (op == "passwd") {
            if (tokens.size() != 3 && tokens.size() != 4)
                throw std::invalid_argument("Invalid argument count");
            if (!validUserIdOrPassword(tokens[1]) || !validUserIdOrPassword(tokens[2]))
                throw std::invalid_argument("Invalid argument format");
            if (tokens.size() == 3) {
                accountManager_.changePassword(tokens[1], "", tokens[2]);
            }
            else {
                if (!validUserIdOrPassword(tokens[3]))
                    throw std::invalid_argument("Invalid argument format");
                accountManager_.changePassword(tokens[1], tokens[2], tokens[3]);
            }
        }
        else if (op == "useradd") {
            if (tokens.size() != 5)
                throw std::invalid_argument("Invalid argument count");
            if (!validUserIdOrPassword(tokens[1]) || !validUserIdOrPassword(tokens[2])) 
                throw std::invalid_argument("Invalid argument format");
            if (!validPrivilege(tokens[3]))
                throw std::invalid_argument("Invalid argument format");
            if (!validUsername(tokens[4]))
                throw std::invalid_argument("Invalid argument format");
            accountManager_.addAccount(tokens[1], tokens[2], static_cast<int>(tokens[3][0] - '0'), tokens[4]);
        }
        else if (op == "delete") {
            if (tokens.size() != 2) 
                throw std::invalid_argument("Invalid argument count");
            if (!validUserIdOrPassword(tokens[1])) 
                throw std::invalid_argument("Invalid argument format");
            accountManager_.deleteAccount(tokens[1]);
        }
        else if (op == "show") {
            // show or show finance
            if (tokens.size() == 1) { // show

            }
            else if (tokens.size() == 2) { // show finance
                if (tokens[1] != "finance") throw std::invalid_argument("Invalid argument format");
                
            }
            else throw std::invalid_argument("Invalid argument count");
        }
        else if (op == "buy") {
            if (tokens.size() != 3)
                throw std::invalid_argument("Invalid argument count");
            if (!validISBN(tokens[1])) 
                throw std::invalid_argument("Invalid argument format");
            std::string ISBN = tokens[1];
            // int quantity = std::stoi(tokens[2]);  判断？
        }
        else if (op == "select") {
            if (tokens.size() != 2)
                throw std::invalid_argument("Invalid argument count");
            if (!validISBN(tokens[1])) 
                throw std::invalid_argument("Invalid argument format");
            bookManager_.select(tokens[1]);
        }
        else if (op == "modify") {
            
        }
        else if (op == "import") {
            
        }
        else if (op == "report") {
            // report finance

            // report employee   
        }
        else if (op == "log") {
            
        }
        else throw std::invalid_argument("Unknown command");
    }
    catch (const std::invalid_argument&) {
        std::cout << "Invalid\n";
    }
    return true;
}