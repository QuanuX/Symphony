// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <sdv/provider.hpp>
#include <sdv/replay/cut.hpp>
#include <stdexcept>
#include <utility>

namespace sdv::replay {
// The host supplies an explicit arrival-ordered request list and separately
// established coverage. A successful lookup by itself cannot prove continuity.
inline Source read_prefix(const v1::Session &session, std::string_view head,
                          std::span<const v1::Id> request_ids,
                          bool complete_prefix) {
  if (!complete_prefix || request_ids.empty() || request_ids.size() > 65536 ||
      head.empty() || head.size() > 128)
    throw std::invalid_argument("expected a covered, bounded SDK prefix");
  const auto &desc = session.descriptor();
  Source result{desc.provider,      desc.dataset, std::string(head),
                request_ids.size(), true,         {}};
  std::size_t budget = 64U << 20;
  for (auto id : request_ids) {
    auto obs = session.read(id, head);
    if (!obs || obs->receipt.arrival != result.rows.size() + 1 ||
        obs->receipt.generation != obs->receipt.arrival)
      throw std::invalid_argument("incomplete or unordered SDK prefix");
    if (obs->payload.value) {
      if (obs->payload.value->size() > budget)
        throw std::invalid_argument("SDK prefix too large");
      budget -= obs->payload.value->size();
    }
    result.rows.push_back({id, obs->receipt.arrival, obs->receipt.generation,
                           std::move(obs->receipt.root),
                           obs->payload.ingress_ns, obs->payload.exchange_ns,
                           std::move(obs->payload.value)});
  }
  return result;
}
} // namespace sdv::replay
