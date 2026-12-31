// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <array>
#include <memory>
#include <openssl/evp.h>
#include <sdv/replay/cut.hpp>
#include <set>
#include <stdexcept>

namespace sdv::replay {
namespace {
void require(bool valid, const char *detail) {
  if (!valid)
    throw std::invalid_argument(detail);
}
void checked(int ok) {
  if (ok != 1)
    throw std::runtime_error("SHA-256 operation failed");
}
class Digest {
  std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> ctx_{EVP_MD_CTX_new(),
                                                               EVP_MD_CTX_free};

public:
  explicit Digest(std::string_view domain) {
    if (!ctx_)
      throw std::bad_alloc();
    checked(EVP_DigestInit_ex(ctx_.get(), EVP_sha256(), nullptr));
    bytes(domain);
  }
  void number(std::uint64_t v) {
    std::array<unsigned char, 8> field{};
    for (auto &octet : field) {
      octet = static_cast<unsigned char>(v);
      v >>= 8;
    }
    checked(EVP_DigestUpdate(ctx_.get(), field.data(), field.size()));
  }
  void bytes(std::string_view s) {
    number(s.size());
    if (!s.empty())
      checked(EVP_DigestUpdate(ctx_.get(), s.data(), s.size()));
  }
  void identity(std::string_view s) {
    require(
        !s.empty() && s.size() <= 256 &&
            std::all_of(s.begin(), s.end(),
                        [](unsigned char x) { return x >= 0x20 && x <= 0x7e; }),
        "expected bounded printable identity");
    bytes(s);
  }
  void pin(std::string_view s) {
    require(s.size() == 64 && s.find_first_not_of("0123456789abcdef") ==
                                  std::string_view::npos,
            "invalid SHA-256 reference");
    bytes(s);
  }
  std::string finish() {
    std::array<unsigned char, EVP_MAX_MD_SIZE> buffer{};
    unsigned int size{};
    checked(EVP_DigestFinal_ex(ctx_.get(), buffer.data(), &size));
    checked(size == 32);
    constexpr std::string_view digits = "0123456789abcdef";
    std::string hex;
    hex.reserve(64);
    for (unsigned i = 0; i < size; ++i) {
      hex += digits[buffer[i] >> 4];
      hex += digits[buffer[i] & 15U];
    }
    return hex;
  }
};
} // namespace

std::string Cut::seal(std::int64_t event_ns, std::span<const Source> sources) {
  require(!sources.empty() && sources.size() <= 64,
          "source count outside cut limits");
  Digest h("symphony.sdv.cut.v1");
  h.number(static_cast<std::uint64_t>(event_ns));
  h.number(sources.size());
  std::set<std::pair<std::string_view, std::string_view>> seen;
  std::size_t remaining = 65536, budget = 64U << 20;
  for (const auto &s : sources) {
    require(s.complete_prefix, "source declares missing or unknown positions");
    require(s.rows.size() == s.known_through && s.rows.size() <= remaining,
            "missing, excess or oversized prefix");
    remaining -= s.rows.size();
    h.identity(s.provider);
    h.identity(s.dataset);
    h.identity(s.snapshot);
    require(seen.emplace(s.provider, s.dataset).second,
            "duplicate data source");
    h.number(s.known_through);
    std::uint64_t next = 1;
    std::set<std::uint64_t> requests;
    for (const auto &o : s.rows) {
      require(o.arrival == next && o.generation == next,
              "gap or repeated position");
      ++next;
      require(o.request_id && requests.insert(o.request_id).second,
              "missing or repeated request");
      h.number(o.request_id);
      h.number(o.arrival);
      h.number(o.generation);
      h.identity(o.receipt_root);
      h.number(static_cast<std::uint64_t>(o.ingress_ns));
      h.number(static_cast<std::uint64_t>(o.exchange_ns));
      h.number(o.value.has_value());
      if (o.value) {
        require(o.value->size() <= budget, "input bytes exceed cut limit");
        budget -= o.value->size();
        h.bytes(*o.value);
      }
    }
  }
  return h.finish();
}
Cut Cut::verify(std::int64_t event_ns, std::span<const Source> sources,
                std::string_view expected) {
  Cut c;
  c.event_ns_ = event_ns;
  c.digest_ = seal(event_ns, sources);
  require(expected == c.digest_, "cut digest differs from trusted expectation");
  for (const auto &s : sources) {
    Source selected{s.provider,      s.dataset,         s.snapshot,
                    s.known_through, s.complete_prefix, {}};
    for (const auto &row : s.rows)
      if (row.exchange_ns <= event_ns)
        selected.rows.push_back(row);
    c.sources_.push_back(std::move(selected));
  }
  return c;
}

std::string bind_decision(const Cut &c, const Decision &d) {
  Digest h("symphony.sdv.decision.v1");
  h.pin(c.digest());
  h.identity(d.id);
  h.pin(d.strategy_sha256);
  h.pin(d.configuration_sha256);
  h.pin(d.state_sha256);
  h.number(d.parent_sha256.has_value());
  if (d.parent_sha256)
    h.pin(*d.parent_sha256);
  require(d.output.size() <= (1U << 20), "decision output exceeds limit");
  h.bytes(d.output);
  return h.finish();
}
std::optional<Divergence> first_divergence(const Cut &left, const Decision &a,
                                           const Cut &right,
                                           const Decision &b) {
  const auto da = bind_decision(left, a), db = bind_decision(right, b);
  if (da == db)
    return std::nullopt;
  if (left.event_ns() != right.event_ns())
    return Divergence{Difference::event_time, {}, {}};
  const auto x = left.visible(), y = right.visible();
  auto count = std::min(x.size(), y.size());
  for (std::size_t i = 0; i < count; ++i) {
    const auto &p = x[i], &q = y[i];
    if (p.provider != q.provider || p.dataset != q.dataset)
      return Divergence{Difference::source, i, {}};
    const auto n = std::min(p.rows.size(), q.rows.size());
    for (std::size_t j = 0; j < n; ++j)
      if (p.rows[j] != q.rows[j])
        return Divergence{Difference::row, i,
                          std::min(p.rows[j].arrival, q.rows[j].arrival)};
    const auto common = std::min(p.known_through, q.known_through);
    if (p.rows.size() != q.rows.size()) {
      // A row hidden by the event-time filter on one side can differ inside
      // the shared prefix, before either arrival limit changes visibility.
      const auto extra =
          p.rows.size() > n ? p.rows[n].arrival : q.rows[n].arrival;
      if (extra <= common)
        return Divergence{Difference::row, i, extra};
    }
    if (p.known_through != q.known_through)
      return Divergence{Difference::frontier, i, common + 1};
    if (p.snapshot != q.snapshot)
      return Divergence{Difference::snapshot, i, {}};
  }
  if (x.size() != y.size())
    return Divergence{Difference::source, count, {}};
  return Divergence{left.digest() != right.digest() ? Difference::hidden_prefix
                                                    : Difference::decision,
                    {},
                    {}};
}
} // namespace sdv::replay
