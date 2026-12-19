#include <iostream>
#include "../include/command.hpp"

int main() {
    std::ios::sync_with_stdio(0);
    std::cin.tie(0); std::cout.tie(0);
    
    CommandProcessor processor;
    std::string line;

    while (std::getline(std::cin, line)) {
        if (!processor.execute(line)) break;
    }

    return 0;
}