#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <stdexcept>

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
    bool operator> (const Item &other) const {
        return !(*this < other);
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

template <class T>
class RecordFile {
private:
    std::fstream file_;
    std::streamoff headerSize_;
    std::streamoff offsetOf(int slot) const {
        return headerSize_ + slot * sizeof(T);
    }

public:
    explicit RecordFile(const std::string& path, std::streamoff headerSize = 0) : headerSize_(headerSize) {
        if (!std::filesystem::exists(path)) {
            std::ofstream create(path, std::ios::binary);
            if (!create)    
                throw std::runtime_error("can't create " + path);
        }

        file_.open(path, std::ios::in | std::ios::out | std::ios::binary);
        if (!file_) throw std::runtime_error("can't open " + path);
    }

    void read(int slot, T& record) {
        if (!file_.seekg(offsetOf(slot))) throw std::runtime_error("can't seek to record");
        
        T temp{};
        if (!file_.read(reinterpret_cast<char*>(&temp), sizeof(T))) 
            throw std::runtime_error("incomplete record");
        record = temp;
    }

    void write(int slot, const T& record) {
        if (!file_.seekp(offsetOf(slot))) throw std::runtime_error("can't seek to record");
        if (!file_.write(reinterpret_cast<const char*>(&record), sizeof(record)))
            throw std::runtime_error("can't write record");
    }

    int append(const T& record) {
        if (!file_.seekp(0, std::ios::end))
            throw std::runtime_error("can't seek to file end");
        std::streamoff total = file_.tellp();
        if (total == -1)
            throw std::runtime_error("cannot get file size");
        
        auto size = static_cast<std::streamoff>(sizeof(T));
        auto new_slot = (total - headerSize_) / size;
        if (!file_.write(reinterpret_cast<const char*>(&record), sizeof(record))) 
            throw std::runtime_error("cannot append record");
        return static_cast<int>(new_slot); // 返回当前槽位
    }

    template <class H>
    void readHeader(H& header) {
        if (!file_.seekg(0) || !file_.read(reinterpret_cast<char*>(&header), sizeof(H))) 
            throw std::runtime_error("can't read file header");
    }

    template <class H>
    void writeHeader(const H& header) {
        if (!file_.seekp(0) || !file_.write(reinterpret_cast<const char*>(&header), sizeof(H))) 
            throw std::runtime_error("can't write file header");
    }
};

class DiskIndex {
private:
    RecordFile<Block> blocks_;
    RecordFile<DirectoryEntry> directory_;

    // 返回第一个 maxItem >= target 的目录下标。
    // 如果所有目录项都小于 target，返回 blockCount。
    int locate(const Item& target, int blockCount) {
        int l = 0, r = blockCount;
        while (l < r) {
            int mid = l + r >> 1;
            DirectoryEntry entry;
            directory_.read(mid, entry);
            if (entry.maxItem < target) l = mid + 1;
            else r = mid; 
        }
        return l;
        // file.seekg(offsetof(slot));
    }

public:
    DiskIndex() : blocks_("blocks.dat"), directory_("index.dat", sizeof(Header)) {
        if (std::filesystem::file_size("index.dat") == 0) {
            directory_.writeHeader(Header{});
        }
    }
    void ins(const std::string& index, int value) {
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
    void del(const std::string& index, int value) {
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
    void find(const std::string& index) {
        // 找 {index, 0}
        Header header;
        directory_.readHeader(header);
        int blockCount = header.blockCount;

        if (!blockCount) {
            std::cout << "null\n";
            return;
        }
        Item item = Item(index, 0);
        
        int dirIndex = locate(item, blockCount);
        if (dirIndex == blockCount) {
            std::cout << "null\n";
            return;
        }

        bool flag = 0;
        while (dirIndex < blockCount) {
            DirectoryEntry entry{};
            directory_.read(dirIndex, entry);
            Block block{};
            blocks_.read(entry.slot, block);

            for (int i = 1; i <= block.count; i++) {
                if (std::strcmp(block.items[i].index, index.c_str()) > 0) break;
                if (block.items[i].index == index) {
                    if (!flag) std::cout << block.items[i].value;
                    else std::cout << " " << block.items[i].value;
                    flag = 1;
                }
            }
            if (!flag) {
                std::cout << "null\n";
                return;
            }
            if (std::strcmp(entry.maxItem.index, index.c_str()) > 0) break;
            dirIndex++;
        }
        std::cout << "\n";
    }
};

int n, value;
std::string op, key;

int main() {
    std::cin >> n;
    // blocks.dat 存一个个固定大小的 Block
    RecordFile<Block> blocks("blocks.dat");
    // index.dat 文件头存有效块数，后面每项存「块内最大二元组、块的磁盘槽位」
    RecordFile<DirectoryEntry> directory("index.dat", sizeof(Header));
    DiskIndex diskIndex;
    while (n--) {
        std::cin >> op >> key;
        if (op == "insert") {
            std::cin >> value;
            diskIndex.ins(key, value);
        }
        else if (op == "delete") {
            std::cin >> value;
            diskIndex.del(key, value);
        }
        else diskIndex.find(key);        
    }
    return 0;
}