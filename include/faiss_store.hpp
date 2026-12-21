#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace faiss { struct Index; }

namespace store {

struct Document {
    std::int64_t id = -1;
    std::string file;
    std::string title;
    std::string content;
};

struct Hit {
    const Document* doc;
    float score;   // скалярное произведение = косинус (векторы нормированы)
};

class FaissStore {
public:
    explicit FaissStore(const std::filesystem::path& dir);
    ~FaissStore();

    std::vector<Hit> search(const std::vector<float>& query, int k) const;

    std::int64_t size() const;
    int dim() const;
    const std::vector<Document>& documents() const { return docs_; }

private:
    std::unique_ptr<faiss::Index> index_;
    std::vector<Document> docs_;
    std::unordered_map<std::int64_t, std::size_t> byId_;
};

}  // namespace store