// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace sdv::v1 {
using Id = std::uint64_t;
inline constexpr unsigned protocol_version = 1;
inline constexpr std::size_t max_value_bytes = 1'048'576;

enum class Operation : unsigned { read = 1, append = 2, reconcile = 4, recover = 8 };
enum class Persistence { memory, local_commit };
enum class Code {
  invalid,
  unsupported,
  denied,
  conflict,
  stale,
  limit,
  corrupt,
  unavailable,
  outcome_unknown,
  unresolved
};

class Error final : public std::runtime_error {
public:
  Error(Code code, const char *message) : std::runtime_error(message), code_(code) {}
  [[nodiscard]] Code code() const noexcept { return code_; }

private:
  Code code_;
};

constexpr unsigned flag(Operation op) noexcept { return static_cast<unsigned>(op); }
inline constexpr unsigned read_only = flag(Operation::read);
inline constexpr unsigned all_operations =
    read_only | flag(Operation::append) | flag(Operation::reconcile) | flag(Operation::recover);

struct Descriptor {
  std::string provider, dataset;
  unsigned version = protocol_version;
  unsigned operations = read_only;
  Persistence persistence = Persistence::memory;
  std::size_t byte_limit = max_value_bytes;
  [[nodiscard]] bool supports(Operation op) const noexcept { return (operations & flag(op)) != 0; }
  bool operator==(const Descriptor &) const = default;
};

struct Payload {
  std::int64_t ingress_ns, exchange_ns;
  std::optional<std::string> value; // null, present-empty and arbitrary bytes are distinct
  bool operator==(const Payload &) const = default;
};

struct Request {
  Id request_id;
  std::string parent; // empty only for the initial commit
  Payload payload;
  bool operator==(const Request &) const = default;
};

struct Receipt {
  Id request_id, arrival, generation;
  std::string root;
  bool operator==(const Receipt &) const = default;
};

struct Observation {
  Receipt receipt;
  Payload payload;
  bool operator==(const Observation &) const = default;
};

// Views are borrowed only for this policy call. The host authenticates both
// the principal and the implementation before creating a session.
struct Access {
  const Descriptor &descriptor;
  std::string_view principal;
  Operation operation;
  Id request_id;
  std::string_view expected_head;
};
using Policy = std::function<bool(const Access &)>;

namespace detail {
inline bool token(std::string_view text) noexcept {
  if (text.empty() || text.size() > 128)
    return false;
  for (unsigned char c : text)
    if (c < 0x21 || c > 0x7e)
      return false;
  return true;
}
inline void validate(const Descriptor &d) {
  if (d.version != protocol_version || (d.operations & ~all_operations) != 0)
    throw Error(Code::unsupported, "unrecognized protocol or capability");
  if (!token(d.provider) || !token(d.dataset) || !d.supports(Operation::read) ||
      d.byte_limit == 0 || d.byte_limit > max_value_bytes ||
      (d.persistence != Persistence::memory && d.persistence != Persistence::local_commit) ||
      ((d.supports(Operation::append) || d.supports(Operation::recover)) &&
       !d.supports(Operation::reconcile)) ||
      (d.supports(Operation::append) && !d.supports(Operation::recover)))
    throw Error(Code::invalid, "invalid provider descriptor");
}
inline void validate(const Request &r, const Descriptor &d) {
  if (!r.request_id || (!r.parent.empty() && !token(r.parent)))
    throw Error(Code::invalid, "invalid request or parent");
  if (r.payload.value && r.payload.value->size() > d.byte_limit)
    throw Error(Code::limit, "value exceeds provider limit");
}
inline void validate(const Receipt &r, Id request_id) {
  if (r.request_id != request_id || !r.arrival || !r.generation || !token(r.root))
    throw Error(Code::corrupt, "invalid receipt");
}
} // namespace detail

// A provider is a host-selected binding to one dataset. Serialize use across
// its sessions. The pending request follows that binding, not the caller.
class Provider {
public:
  virtual ~Provider() = default;
  Provider(const Provider &) = delete;
  Provider &operator=(const Provider &) = delete;
  [[nodiscard]] virtual Descriptor describe() const = 0;

protected:
  explicit Provider(std::optional<Request> pending = {}) : pending_(std::move(pending)) {}

private:
  friend class Session;
  std::optional<Request> pending_;
  virtual std::optional<Observation> fetch(Id request_id, std::string_view head) = 0;
  virtual Receipt commit(const Request &) { throw Error(Code::unsupported, "append unavailable"); }
  // Match the entire request including its original parent and bytes. A miss
  // requires an authoritative check at the unchanged parent.
  virtual std::optional<Receipt> lookup(const Request &) {
    throw Error(Code::unsupported, "reconciliation unavailable");
  }
};

class Session {
public:
  Session(Provider &provider, std::string principal, Policy policy)
      : provider_(provider), descriptor_(provider.describe()), principal_(std::move(principal)),
        policy_(std::move(policy)) {
    detail::validate(descriptor_);
    if (!detail::token(principal_) || !policy_)
      throw Error(Code::denied, "principal and explicit policy required");
    if (provider_.pending_)
      detail::validate(*provider_.pending_, descriptor_);
  }
  [[nodiscard]] const Descriptor &descriptor() const noexcept { return descriptor_; }
  [[nodiscard]] std::optional<Observation> read(Id id, std::string_view head) const {
    authorize(Operation::read, id, head);
    if (!id || !detail::token(head))
      throw Error(Code::invalid, "positive request and exact committed head required");
    auto result = provider_.fetch(id, head);
    if (result) {
      detail::validate(result->receipt, id);
      if (result->payload.value && result->payload.value->size() > descriptor_.byte_limit)
        throw Error(Code::corrupt, "oversized provider response");
    }
    return result;
  }

  // Stage intent before entering the backend. Any unclassified failure keeps
  // the write blocked. Only explicit pre-publication failures permit progress.
  [[nodiscard]] Receipt append(const Request &request) {
    authorize(Operation::append, request.request_id, request.parent);
    detail::validate(request, descriptor_);
    auto &pending = provider_.pending_;
    if (pending)
      throw Error(Code::unresolved, "resolve the earlier write first");
    pending = request;
    try {
      auto result = provider_.commit(*pending);
      detail::validate(result, pending->request_id);
      if (result.root == pending->parent)
        throw Error(Code::corrupt, "commit did not advance the head");
      pending.reset();
      return result;
    } catch (const Error &e) {
      switch (e.code()) {
      case Code::conflict:
      case Code::stale:
      case Code::invalid:
      case Code::limit:
      case Code::unsupported:
      case Code::denied:
        pending.reset();
        throw;
      default:
        break;
      }
    } catch (...) {
      // Even a transport exception after publication may lose the acknowledgement.
    }
    throw Error(Code::outcome_unknown, "commit requires reconciliation");
  }

  [[nodiscard]] std::optional<Receipt> reconcile(const Request &request) const {
    authorize(Operation::reconcile, request.request_id, request.parent);
    return authorized_lookup(request);
  }

  // Release this binding's write block only after fresh reconciliation.
  // Neither a committed outcome nor a confirmed miss triggers a second write.
  [[nodiscard]] std::optional<Receipt> recover(const Request &request) {
    authorize(Operation::recover, request.request_id, request.parent);
    // Checking for an outstanding intent is itself a reconciliation disclosure.
    authorize(Operation::reconcile, request.request_id, request.parent);
    if (!provider_.pending_ || *provider_.pending_ != request)
      throw Error(Code::conflict, "recovery requires the exact outstanding request");
    auto result = authorized_lookup(request);
    provider_.pending_.reset();
    return result;
  }

private:
  Provider &provider_;
  Descriptor descriptor_;
  std::string principal_;
  Policy policy_;
  [[nodiscard]] std::optional<Receipt> authorized_lookup(const Request &request) const {
    detail::validate(request, descriptor_);
    auto result = provider_.lookup(request);
    if (result) {
      detail::validate(*result, request.request_id);
      if (result->root == request.parent)
        throw Error(Code::corrupt, "invalid historical receipt");
    }
    return result;
  }
  void authorize(Operation op, Id id, std::string_view head) const {
    if (!descriptor_.supports(op))
      throw Error(Code::unsupported, "operation unavailable");
    if (!policy_({descriptor_, principal_, op, id, head}))
      throw Error(Code::denied, "operation denied");
    if (provider_.describe() != descriptor_)
      throw Error(Code::stale, "provider binding changed");
  }
};
} // namespace sdv::v1
