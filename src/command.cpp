#include "../include/command.hpp"
#include <set>
#include <iostream>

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

int CommandProcessor::IntegerProcessor(const std::string& s) {
    if (s == "" || s.size() > 10) 
        throw std::invalid_argument("Invalid integer length");
    for (int i = 0; i < s.size(); i++) 
        if (s[i] < '0' || s[i] > '9') 
            throw std::invalid_argument("Invalid integer format");
    long long res = std::stoll(s);
    if (res > 2147483647) 
        throw std::invalid_argument("Integer out of range");
    return static_cast<int>(res);
}

double CommandProcessor::AmountProcessor(const std::string& s) {
    if (s == "" || s.size() > 13) 
        throw std::invalid_argument("Invalid amount length");
    int number_count = 0, dot_count = 0;
    int dot_index = -1;
    for (int i = 0; i < s.size(); i++) {
        if (s[i] >= '0' && s[i] <= '9') number_count++;
        else if (s[i] == '.') {
            dot_count++;
            dot_index = i;
        }
        else throw std::invalid_argument("Invalid amount format");
    }
    if (dot_count > 1 || !number_count) throw std::invalid_argument("Invalid amount format");
    // 1.234 
    if (dot_count == 1 && s.size() - dot_index > 3) throw std::invalid_argument("Invalid amount format");
    // .12
    if (dot_index == 0) throw std::invalid_argument("Invalid amount format");
    // 1.
    if (dot_index == s.size() - 1) throw std::invalid_argument("Invalid amount format");
    double res = std::stod(s);
    return res;
}

std::pair<std::string, std::string> CommandProcessor::ArgumentProcessor(const std::string &s) {
    if (s[0] != '-') throw std::invalid_argument("Invalid argument format");
    int pos = 0;
    for (int i = 1; i < s.size(); i++) 
        if (s[i] == '=') {
            pos = i;
            break;
        }

    if (!pos) throw std::invalid_argument("Missing '='");
    std::string s1 = s.substr(1, pos - 1);
    std::string s2 = s.substr(pos + 1, s.size() - pos - 1);
    if (s2 == "") 
        throw std::invalid_argument("Empty parameter");
    if (s1 == "ISBN") {
        if (!validISBN(s2)) throw std::invalid_argument("Invalid argument format");
    } 
    else if (s1 == "name" || s1 == "author" || s1 == "keyword") {
        if (s2[0] != '"' || s2.back() != '"' || s2.size() < 2) 
            throw std::invalid_argument("Missing quotation marks");
        s2 = s2.substr(1, s2.size() - 2);
        if (s2 == "" || !validBooknameOrAuthorOrKeyword(s2)) 
            throw std::invalid_argument("Invalid argument format");
    }
    else if (s1 != "price") throw std::invalid_argument("Nonexistent parameter");
    return make_pair(s1, s2);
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
            if (tokens.size() > 2 && tokens[1] != "finance") 
                throw std::invalid_argument("Invalid argument count");
            if (tokens.size() == 1) {
                bookManager_.show();
                logManager_.recordOperation(accountManager_.currentUserId(), 
                                accountManager_.currentPrivilege(), "show", "");
            }
            else if (tokens[1] == "finance") { // show finance
                if (accountManager_.currentPrivilege() != 7)
                    throw std::invalid_argument("Insufficient privilege");
                if (tokens.size() > 3) 
                    throw std::invalid_argument("Invalid argument count");
                if (tokens.size() == 2) logManager_.showFinance();
                else logManager_.showFinance(IntegerProcessor(tokens[2]));
            }
            else {
                auto res = ArgumentProcessor(tokens[1]);
                std::string type = res.first, value = res.second;
                if (type == "price") 
                    throw std::invalid_argument("Unsupported filter type");
                bookManager_.show(type, value);
                logManager_.recordOperation(accountManager_.currentUserId(), 
                                accountManager_.currentPrivilege(), "show", "");
            }
        }
        else if (op == "buy") {
            if (tokens.size() != 3)
                throw std::invalid_argument("Invalid argument count");
            if (!validISBN(tokens[1])) 
                throw std::invalid_argument("Invalid argument format");
            int quantity = IntegerProcessor(tokens[2]);
            bookManager_.buy(tokens[1], quantity);
        }
        else if (op == "select") {
            if (tokens.size() != 2)
                throw std::invalid_argument("Invalid argument count");
            if (!validISBN(tokens[1])) 
                throw std::invalid_argument("Invalid argument format");
            bookManager_.select(tokens[1]);
        }
        else if (op == "modify") {
            if (tokens.size() == 1) 
                throw std::invalid_argument("Invalid argument count");
            BookModification changes{};
            std::set<std::string> check;
            for (int i = 1; i < tokens.size(); i++) {
                auto res = ArgumentProcessor(tokens[i]);
                std::string type = res.first, value = res.second;
                check.insert(type);
                if (type == "ISBN") 
                    changes.ISBN = value;
                if (type == "name") 
                    changes.name = value;
                if (type == "author") 
                    changes.author = value;
                if (type == "keyword") 
                    changes.Keyword = value;
                if (type == "price") 
                    changes.price = AmountProcessor(value);
            }
            if (check.size() < tokens.size() - 1)
                throw std::invalid_argument("Duplicate parameter types");
            bookManager_.modify(changes);
        }
        else if (op == "import") {
            if (tokens.size() != 3)
                throw std::invalid_argument("Invalid argument count");
            int Quantity = IntegerProcessor(tokens[1]);
            double TotalCost = AmountProcessor(tokens[2]);
            bookManager_.import(Quantity, TotalCost);
        }
        else if (op == "report") {
            // report finance & report employee
            if (tokens.size() != 2) 
                throw std::invalid_argument("Invalid argument count");
            if (accountManager_.currentPrivilege() != 7)
                throw std::invalid_argument("Insufficient privilege");

            if (tokens[1] == "finance") logManager_.reportFinance();
            else if (tokens[1] == "employee") logManager_.reportEmployee();
            else throw std::invalid_argument("Unknown report type");
        }
        else if (op == "log") {
            if (tokens.size() != 1)
                throw std::invalid_argument("Invalid argument count");
            if (accountManager_.currentPrivilege() != 7)
                throw std::invalid_argument("Insufficient privilege");
            logManager_.showLog();
        }
        else throw std::invalid_argument("Unknown command");
    }
    catch (const std::invalid_argument& e) {
        std::cerr << e.what() << '\n';
        std::cout << "Invalid\n";
    }
    return true;
}