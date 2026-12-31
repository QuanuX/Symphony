// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace sdv::replay {
struct Observation {
  std::uint64_t request_id{}, arrival{}, generation{};
  std::string receipt_root;
  std::int64_t ingress_ns{}, exchange_ns{};
  std::optional<std::string> value;
  bool operator==(const Observation &) const = default;
};
struct Source {
  std::string provider, dataset, snapshot;
  std::uint64_t known_through{};
  bool complete_prefix{};
  std::vector<Observation> rows;
};

// Admission requires a closed, authenticated source prefix. The verifier
// compares a separately retained cut digest and owns only the
// event-time-eligible rows.
class Cut final {
public:
  static std::string seal(std::int64_t event_ns,
                          std::span<const Source> sources);
  static Cut verify(std::int64_t event_ns, std::span<const Source> sources,
                    std::string_view expected_sha256);
  std::string_view digest() const & noexcept { return digest_; }
  std::string_view digest() const && = delete;
  std::int64_t event_ns() const noexcept { return event_ns_; }
  std::span<const Source> visible() const & noexcept { return sources_; }
  std::span<const Source> visible() const && = delete;

private:
  Cut() = default;
  std::int64_t event_ns_{};
  std::string digest_;
  std::vector<Source> sources_;
};

struct Decision {
  std::string id, strategy_sha256, configuration_sha256, state_sha256;
  std::optional<std::string> parent_sha256;
  std::string output;
};
std::string bind_decision(const Cut &, const Decision &);

enum class Difference {
  event_time,
  source,
  frontier,
  row,
  snapshot,
  hidden_prefix,
  decision
};
struct Divergence {
  Difference kind;
  std::optional<std::size_t> source_index;
  std::optional<std::uint64_t> arrival;
};
// First by declared source order and arrival. No cross-feed clock ordering.
std::optional<Divergence> first_divergence(const Cut &, const Decision &,
                                           const Cut &, const Decision &);
} // namespace sdv::replay
