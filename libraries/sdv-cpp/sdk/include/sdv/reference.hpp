// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <sdv/provider.hpp>

#include <atomic>
#include <limits>
#include <map>

namespace sdv::v1 {
namespace detail {
// Allocate identities only. Dataset state remains serialized by its host.
inline Id allocate_instance(std::atomic<Id> &last) {
  auto prior = last.load(std::memory_order_relaxed);
  while (prior != std::numeric_limits<Id>::max()) {
    if (last.compare_exchange_weak(prior, prior + 1, std::memory_order_relaxed))
      return prior + 1;
  }
  throw Error(Code::limit, "reference instance IDs exhausted");
}
} // namespace detail

// An independent, bounded in-memory implementation. Its opaque roots identify
// revisions within this process only. It makes no integrity or durability claim.
class Reference final : public Provider {
public:
  explicit Reference(std::string dataset)
      : descriptor_{"reference", std::move(dataset), protocol_version, all_operations,
                    Persistence::memory},
        instance_(std::to_string(detail::allocate_instance(last_instance_)) + "-") {}
  [[nodiscard]] Descriptor describe() const override { return descriptor_; }

private:
  inline static constinit std::atomic<Id> last_instance_{0};
  Descriptor descriptor_;
  std::string instance_, head_;
  std::map<Id, std::pair<Request, Receipt>> entries_;
  std::optional<Observation> fetch(Id id, std::string_view head) override {
    if (head != head_)
      throw Error(Code::stale, "reference head changed");
    const auto it = entries_.find(id);
    if (it == entries_.end())
      return std::nullopt;
    return Observation{it->second.second, it->second.first.payload};
  }
  std::optional<Receipt> lookup(const Request &request) override {
    const auto it = entries_.find(request.request_id);
    if (it != entries_.end()) {
      if (it->second.first != request)
        throw Error(Code::conflict, "changed request");
      return it->second.second;
    }
    if (request.parent != head_)
      throw Error(Code::stale, "reference parent changed");
    return std::nullopt;
  }
  Receipt commit(const Request &request) override {
    if (auto previous = lookup(request))
      return *previous;
    if (entries_.size() >= 64)
      throw Error(Code::limit, "reference dataset is full");
    const Id next = entries_.size() + 1;
    std::string root = instance_ + std::to_string(next);
    Receipt result{request.request_id, next, next, root};
    entries_.emplace(request.request_id, std::make_pair(request, result));
    head_.swap(root);
    return result;
  }
};
} // namespace sdv::v1
