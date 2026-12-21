#include "faiss_store.hpp"

#include "embedding.hpp"

#include <faiss/Index.h>
#include <faiss/index_io.h>
#include <faiss/impl/FaissException.h>

#include <nlohmann/json.hpp>

#include <fstream>

namespace fs = std::filesystem;
using nlohmann::json;

namespace store {

namespace {

json readJson(const fs::path& p) {
    std::ifstream in(p);
    if (!in) throw std::runtime_error("cannot open " + p.string());

    try {
        return json::parse(in);
    } catch (const json::exception& e) {
        throw std::runtime_error("cannot parse " + p.string() + ": " + e.what());
    }
}

void checkEmbeddingParams(const fs::path& p) {
    if (!fs::exists(p)) return;   // файл необязательный

    json e = readJson(p);
    auto expect = [&](const char* key, const json& want) {
        if (e.contains(key) && e[key] != want)
            throw std::runtime_error(p.string() + ": " + key + " = " + e[key].dump() +
                                     ", C++ embedding expects " + want.dump());
    };

    expect("scheme", "hash-word-char3");
    expect("dim", emb::kDim);
    expect("ngram", emb::kN);
    expect("hash", "fnv1a64");
}

}  // namespace

FaissStore::FaissStore(const fs::path& dir) {
    const fs::path indexPath = dir / "index.faiss";
    const fs::path docsPath = dir / "documents.json";

    if (!fs::is_directory(dir)) throw std::runtime_error("index directory not found: " + dir.string());
    if (!fs::exists(indexPath)) throw std::runtime_error("missing " + indexPath.string());
    if (!fs::exists(docsPath)) throw std::runtime_error("missing " + docsPath.string());

    checkEmbeddingParams(dir / "embedding.json");

    try {
        index_.reset(faiss::read_index(indexPath.string().c_str()));
    } catch (const faiss::FaissException& e) {
        throw std::runtime_error("cannot read FAISS index " + indexPath.string() + ": " + e.what());
    }
    if (index_->d != static_cast<int>(emb::kDim))
        throw std::runtime_error("index dimension " + std::to_string(index_->d) +
                                 " != embedding dimension " + std::to_string(emb::kDim));
    if (index_->metric_type != faiss::METRIC_INNER_PRODUCT)
        throw std::runtime_error("index metric must be inner product (IndexFlatIP)");

    json arr = readJson(docsPath);
    if (!arr.is_array()) throw std::runtime_error(docsPath.string() + ": root must be an array");

    docs_.reserve(arr.size());
    for (const json& o : arr) {
        for (const char* key : {"id", "file", "title", "content"})
            if (!o.contains(key))
                throw std::runtime_error(docsPath.string() + ": object without field '" + key + "'");

        Document d{o["id"].get<std::int64_t>(), o["file"].get<std::string>(),
                   o["title"].get<std::string>(), o["content"].get<std::string>()};

        if (!byId_.emplace(d.id, docs_.size()).second)
            throw std::runtime_error(docsPath.string() + ": duplicate id " + std::to_string(d.id));

        docs_.push_back(std::move(d));
    }

    if (static_cast<std::int64_t>(docs_.size()) != index_->ntotal)
        throw std::runtime_error("index has " + std::to_string(index_->ntotal) + " vectors, but " +
                                 docsPath.string() + " has " + std::to_string(docs_.size()) + " documents");
}

FaissStore::~FaissStore() = default;

std::int64_t FaissStore::size() const { return index_->ntotal; }
int FaissStore::dim() const { return index_->d; }

std::vector<Hit> FaissStore::search(const std::vector<float>& query, int k) const {
    if (query.size() != static_cast<std::size_t>(index_->d))
        throw std::invalid_argument("query vector has wrong dimension");

    std::vector<float> D(k);
    std::vector<faiss::idx_t> I(k);

    index_->search(1, query.data(), k, D.data(), I.data());

    std::vector<Hit> hits;
    for (int i = 0; i < k; ++i) {
        if (I[i] < 0) continue;   // документов меньше, чем k
        auto it = byId_.find(I[i]);
        if (it == byId_.end())
            throw std::runtime_error("index returned id " + std::to_string(I[i]) +
                                     " that is absent in documents.json");

        hits.push_back({&docs_[it->second], D[i]});
    }

    return hits;
}

}  // namespace store