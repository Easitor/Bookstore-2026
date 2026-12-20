#ifndef RECORD_FILE_HPP
#define RECORD_FILE_HPP

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
template <class T>
class RecordFile {
private:
    std::fstream file_;
    std::streamoff headerSize_;
    std::streamoff offsetOf(int slot) const {
        if (slot < 0) throw std::out_of_range("invalid slot");
        return headerSize_ + static_cast<std::streamoff>(slot) * static_cast<std::streamoff>(sizeof(T));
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
        if (!file_.seekg(offsetOf(slot))) 
            throw std::runtime_error("can't seek to record");
        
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

    int size() {
        if (!file_.seekg(0, std::ios::end))
            throw std::runtime_error("can't seek to file end");
        std::streamoff total = file_.tellp();
        if (total < headerSize_) 
            throw std::runtime_error("Invalid file size");

        int res = (total - headerSize_) / sizeof(T);
        return res;
    }
};
#endif