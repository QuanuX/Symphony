// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <bit>
#include <sdv/replay/sbv.hpp>
#include <stdexcept>
#include <thread>

namespace sdv::replay {
namespace {
// Narrow projection from the original wire bytes of one authorized DBN MBO
// record. The caller's SQAV binding selects this profile and admits the file.
template <class T> T little(std::string_view bytes, std::size_t position) {
  std::uint64_t v = 0;
  for (std::size_t i = 0; i < sizeof(T); ++i)
    v |= std::uint64_t{static_cast<unsigned char>(bytes.at(position + i))}
         << (8 * i);
  return static_cast<T>(v);
}
sbv_mbo_event_v1 project(const Observation &row, std::size_t width) {
  if (!row.value || row.value->size() != width || (width != 56 && width != 64))
    throw std::invalid_argument("incomplete or mixed MBO records");
  const std::string_view v = *row.value;
  if (little<std::uint8_t>(v, 0) * 4U != width ||
      little<std::uint8_t>(v, 1) != 160 || row.exchange_ns < 0 ||
      little<std::uint64_t>(v, 8) !=
          static_cast<std::uint64_t>(row.exchange_ns))
    throw std::invalid_argument("MBO type, length or exchange time differs");
  return {sizeof(sbv_mbo_event_v1),
          SBV_PROVIDER_ABI_V1,
          row.arrival - 1,
          little<std::uint16_t>(v, 2),
          little<std::uint32_t>(v, 4),
          little<std::uint64_t>(v, 8),
          little<std::uint64_t>(v, 16),
          std::bit_cast<std::int64_t>(little<std::uint64_t>(v, 24)),
          little<std::uint32_t>(v, 32),
          little<std::uint8_t>(v, 36),
          little<std::uint8_t>(v, 37),
          little<std::uint8_t>(v, 38),
          little<std::uint8_t>(v, 39),
          little<std::uint64_t>(v, 40),
          std::bit_cast<std::int32_t>(little<std::uint32_t>(v, 48)),
          little<std::uint32_t>(v, 52),
          width == 64 ? 1U : 0U,
          width == 64 ? little<std::uint64_t>(v, 56) : 0U};
}
struct Prefix {
  const std::span<const sbv_mbo_event_v1> rows;
  const std::thread::id thread = std::this_thread::get_id();
  static std::int32_t read(void *token, std::uint64_t ordinal,
                           sbv_mbo_event_v1 *out) noexcept {
    if (!token || !out)
      return SBV_PROVIDER_INVALID_INPUT;
    const auto &p = *static_cast<const Prefix *>(token);
    if (p.thread != std::this_thread::get_id() || ordinal >= p.rows.size() ||
        out->struct_size < sizeof(*out) ||
        out->abi_version != SBV_PROVIDER_ABI_V1)
      return SBV_PROVIDER_INVALID_INPUT;
    *out = p.rows[static_cast<std::size_t>(ordinal)];
    return SBV_PROVIDER_OK;
  }
};
} // namespace

void visit_mbo(const Cut &cut, std::size_t source_index,
               const StrategyVisitor &visit) {
  if (!visit || source_index >= cut.visible().size())
    throw std::invalid_argument("missing visitor or source");
  const Source &source = cut.visible()[source_index];
  if (source.rows.empty() || source.rows.size() != source.known_through ||
      !source.rows.front().value)
    throw std::invalid_argument(
        "MBO replay requires a nonempty complete ordinal prefix");
  const auto width = source.rows.front().value->size();
  std::vector<sbv_mbo_event_v1> events;
  events.reserve(source.rows.size());
  for (const auto &row : source.rows)
    events.push_back(project(row, width));
  // Complete all input validation before the first user callback. Expose only
  // the current prefix, never the backing store for later events.
  std::vector<sbv_mbo_event_v1> prefix;
  prefix.reserve(events.size());
  for (const auto &event : events) {
    prefix.push_back(event);
    Prefix active{prefix};
    const sbv_event_reader_v1 reader{sizeof(sbv_event_reader_v1),
                                     SBV_PROVIDER_ABI_V1,
                                     0,
                                     prefix.size(),
                                     &active,
                                     Prefix::read};
    const sbv_mbo_event_v1 current = event;
    visit({sizeof(sbv_strategy_event_v1), SBV_PROVIDER_ABI_V1, &current,
           &reader});
  }
}
} // namespace sdv::replay
