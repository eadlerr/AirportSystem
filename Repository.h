#pragma once
#include <vector>
#include <memory>
#include <algorithm>
#include "Exceptions.h"

namespace airport {

    template <typename T>
    class Repository {
    private:
        std::vector<std::unique_ptr<T>> items_;
    public:
        Repository() = default;
        Repository(const Repository&) = delete;
        Repository& operator=(const Repository&) = delete;

        void add(std::unique_ptr<T> item) { items_.push_back(std::move(item)); }
        T* at(size_t idx) {
            if (idx >= items_.size()) throw NotFoundException("индекс вне диапазона");
            return items_[idx].get();
        }
        const T* at(size_t idx) const {
            if (idx >= items_.size()) throw NotFoundException("индекс вне диапазона");
            return items_[idx].get();
        }
        size_t size() const { return items_.size(); }
        bool empty() const { return items_.empty(); }
        void clear() { items_.clear(); }
        void removeAt(size_t idx) {
            if (idx >= items_.size()) throw NotFoundException("индекс вне диапазона");
            items_.erase(items_.begin() + idx);
        }
        template <typename Func> void forEach(Func fn) const {
            for (const auto& p : items_) fn(*p);
        }
        template <typename Func> void forEachMut(Func fn) {
            for (auto& p : items_) fn(*p);
        }
        template <typename Pred> T* find(Pred pred) {
            for (auto& p : items_) if (pred(*p)) return p.get();
            return nullptr;
        }
        template <typename Comp> void sortBy(Comp comp) {
            std::sort(items_.begin(), items_.end(),
                [&](const std::unique_ptr<T>& a, const std::unique_ptr<T>& b) { return comp(*a, *b); });
        }
    };

}

