#pragma once
#include <string>
#include <map>
#include <cstring>
#define FILE_APPEND "a"
#define FILE_READ "r"
extern std::map<std::string, std::string> files;
struct FakeFile {
    std::string *p = nullptr;
    size_t pos = 0;
    operator bool() const { return p != nullptr; }
    size_t size() { return p ? p->size() : 0; }
    size_t print(const char *s) {
        if (!p) {
            return 0;
        }
        *p += s;
        return strlen(s);
    }
    size_t print(char c) {
        if (!p) {
            return 0;
        }
        *p += c;
        return 1;
    }
    void close() {}
    bool available() { return p && pos < p->size(); }
    size_t read(uint8_t *b, size_t n) {
        if (!p) {
            return 0;
        }
        n = std::min(n, p->size() - pos);
        memcpy(b, p->data() + pos, n);
        pos += n;
        return n;
    }
};
struct FS {
    bool begin(bool) { return true; }
    void end() {}
    bool format() {
        files.clear();
        return true;
    }
    FakeFile open(const char *p, const char *m) {
        if (*m == 'a') {
            return {&files[p], 0};
        }
        auto i = files.find(p);
        return i == files.end() ? FakeFile{} : FakeFile{&i->second, 0};
    }
    bool exists(const char *p) { return files.count(p); }
    bool remove(const char *p) { return files.erase(p); }
    bool rename(const char *a, const char *b) {
        if (!exists(a)) {
            return false;
        }
        files[b] = files[a];
        files.erase(a);
        return true;
    }
    size_t usedBytes() { return 0; }
    size_t totalBytes() { return 1000000; }
};
extern FS LittleFS;
