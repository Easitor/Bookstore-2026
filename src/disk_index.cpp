#include "../include/disk_index.hpp"

int DiskIndex::locate(const Item& target, int blockCount) {
    int l = 0, r = blockCount;
    while (l < r) {
        int mid = l + r >> 1;
        DirectoryEntry entry;
        directory_.read(mid, entry);
        if (entry.maxItem < target) l = mid + 1;
        else r = mid; 
    }
    return l;
}

DiskIndex::DiskIndex(const std::string &prefix) : blocks_(prefix + "_blocks.dat"), directory_(prefix + "_index.dat", sizeof(Header)) {
    if (std::filesystem::file_size(prefix + "_index.dat") == 0) {
        directory_.writeHeader(Header{});
    }
}

void DiskIndex::ins(const std::string& index, int value) {
    Header header;
    directory_.readHeader(header);
    int blockCount = header.blockCount;

    Item item = Item(index, value);

    if (!blockCount) { // 空目录
        Block now{};
        now.count = 1;
        now.items[1] = item;

        int slot = blocks_.append(now);
        DirectoryEntry entry{now.items[now.count], slot};
        directory_.write(0, entry);

        header.blockCount = 1;
        directory_.writeHeader(header);
        return;
    }
        
    // 非空目录
    int dirIndex = locate(item, blockCount);
    if (dirIndex == blockCount) dirIndex--;
    DirectoryEntry entry{};
    directory_.read(dirIndex, entry);
    Block block{};
    blocks_.read(entry.slot, block);

    int pos = block.count + 1;
    for (int i = 1; i <= block.count; i++) 
        if (item < block.items[i]) {
            pos = i;
            break;
        }
    for (int j = block.count; j >= pos; j--) {
        block.items[j + 1] = block.items[j];
    }
    block.items[pos] = item;
    block.count++;
    if (block.count > BLOCK_CAPACITY) {
        // 拆块
        int oldCount = block.count / 2;
        int newCount = block.count - oldCount;
        Block new_block{};
        new_block.count = newCount;
        for (int i = 1; i <= newCount; i++) {
            new_block.items[i] = block.items[i + oldCount];
        }
        for (int i = oldCount + 1; i <= block.count; i++) {
            block.items[i] = {};
        }
        block.count = oldCount;
        blocks_.write(entry.slot, block);
        entry.maxItem = block.items[block.count];
        directory_.write(dirIndex, entry);

        // 目录项右移
        int slot = blocks_.append(new_block);
        DirectoryEntry new_entry{new_block.items[new_block.count], slot};
        for (int i = blockCount - 1; i > dirIndex; i--) {
            DirectoryEntry moved{};
            directory_.read(i, moved);
            directory_.write(i + 1, moved);
        }
        directory_.write(dirIndex + 1, new_entry);
        
        header.blockCount++;
        directory_.writeHeader(header);
    }
    else {
        blocks_.write(entry.slot, block);
        entry.maxItem = block.items[block.count];
        directory_.write(dirIndex, entry);
    }
}

void DiskIndex::del(const std::string& index, int value) {
    Header header;
    directory_.readHeader(header);
    int blockCount = header.blockCount;
    if (!blockCount) return;

    Item item{index, value};
    int dirIndex = locate(item, blockCount);
    if (dirIndex == blockCount) return;

    DirectoryEntry entry{};
    directory_.read(dirIndex, entry);
    Block block{};
    blocks_.read(entry.slot, block);

    int pos = block.count + 1;
    for (int i = 1; i <= block.count; i++) {
        if (std::strcmp(block.items[i].index, index.c_str()) > 0) break;
        if (block.items[i].index == index && block.items[i].value == value) {
            pos = i;
            break;
        }
    }
    if (pos == block.count + 1) return; // 没找到

    for (int i = pos + 1; i <= block.count; i++) {
        block.items[i - 1] = block.items[i];
    }
    block.count--;
    if (block.count == 0) {
        // 目录项左移
        for (int i = dirIndex + 1; i < blockCount; i++) {
            DirectoryEntry moved{};
            directory_.read(i, moved);
            directory_.write(i - 1, moved);
        }
        
        header.blockCount--;
        directory_.writeHeader(header);
    }
    else {
        blocks_.write(entry.slot, block);
        entry.maxItem = block.items[block.count];
        directory_.write(dirIndex, entry);
    }
}

std::vector<int> DiskIndex::find(const std::string& index) {
    std::vector<int> res;

    // 找 {index, 0}
    Header header;
    directory_.readHeader(header);
    int blockCount = header.blockCount;
    Item item = Item(index, 0);
    int dirIndex = locate(item, blockCount);

    while (dirIndex < blockCount) {
        DirectoryEntry entry{};
        directory_.read(dirIndex, entry);
        Block block{};
        blocks_.read(entry.slot, block);

        for (int i = 1; i <= block.count; i++) {
            int cmp = std::strcmp(block.items[i].index, index.c_str());
            if (cmp > 0) return res;
            if (cmp == 0) res.push_back(block.items[i].value);
        }
        dirIndex++;
    }
    return res;
}

std::vector<int> DiskIndex::all() {
    std::vector<int> res;
    Header header{};
    directory_.readHeader(header);
    int count = header.blockCount;
    for (int i = 0; i < count; i++) {
        DirectoryEntry entry{};
        directory_.read(i, entry);

        Block block{};
        blocks_.read(entry.slot, block);

        for (int j = 1; j <= block.count; j++) {
            res.push_back(block.items[j].value);
        }
    }
    return res;
}