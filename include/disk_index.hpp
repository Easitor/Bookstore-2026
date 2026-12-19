#ifndef DISK_INDEX_HPP
#define DISK_INDEX_HPP
#include <cstring>
#include <vector>
#include "record_file.hpp"

const int BLOCK_CAPACITY = 1000;

struct Item {
    char index[65];
    int value;
    Item() = default;
    Item(const std::string& idx, int val) : value(val) {
        if (idx.size() >= sizeof(index)) throw std::length_error("index is too long");
        std::memcpy(index, idx.c_str(), idx.size() + 1);
    }
    bool operator< (const Item &other) const {
        int cmp = std::strcmp(index, other.index);
        if (cmp) return cmp < 0;
        return value < other.value;
    }
};

struct Block {
    int count = 0;
    Item items[BLOCK_CAPACITY + 5]{}; // 1-based
};

struct Header {
    int blockCount = 0;  // 有效目录项数量
};

struct DirectoryEntry {
    Item maxItem;  // 该块最后一条记录，包含 index 和 value
    int slot;      // 该块在 blocks.dat 里的槽位
};

class DiskIndex {
private:
    RecordFile<Block> blocks_;
    RecordFile<DirectoryEntry> directory_;

    // 返回第一个 maxItem >= target 的目录下标。
    // 如果所有目录项都小于 target，返回 blockCount。
    int locate(const Item& target, int blockCount);

public:
    DiskIndex(const std::string &prefix);
    void ins(const std::string& index, int value);
    void del(const std::string& index, int value);
    std::vector<int> find(const std::string& index);
    std::vector<int> all();
};

#endif