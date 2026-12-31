// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <sdv/provider.hpp>
#include <hivedb/records.hpp>
#include <filesystem>
#include <span>

#ifdef HIVEDB_READER_ONLY
#error "SDV record writes require the full HiveDB SDK"
#endif

namespace sdv::v1 {
namespace detail {
template <class F> inline auto native(F &&action) {
  try {
    return action();
  } catch (const hivedb::Error &e) {
    using E = hivedb::Errc;
    switch (e.code()) {
    case E::invalid_input:
      throw Error(Code::invalid, "invalid HiveDB input");
    case E::unsupported_feature:
      throw Error(Code::unsupported, "unsupported HiveDB feature");
    case E::corrupt:
      throw Error(Code::corrupt, "invalid HiveDB evidence");
    case E::capacity:
      throw Error(Code::limit, "HiveDB capacity exceeded");
    case E::stale_head:
      throw Error(Code::stale, "HiveDB head changed");
    case E::conflict:
      throw Error(Code::conflict, "HiveDB request conflict");
    case E::outcome_unknown:
      throw Error(Code::outcome_unknown, "uncertain HiveDB outcome");
    default:
      throw Error(Code::unavailable, "HiveDB store unavailable");
    }
  }
}

inline hivedb::Digest digest(std::string_view text) {
  if (text.empty())
    return {};
  const auto parsed = hivedb::parse_digest(text);
  if (parsed == hivedb::Digest{} || hivedb::hex(parsed) != text)
    throw Error(Code::invalid, "noncanonical record head");
  return parsed;
}
} // namespace detail

// The host supplies an existing, dedicated record directory, identifies the
// exact stream/epoch/file and keeps the binding stable during the session.
class HiveDBRecords final : public Provider {
public:
  HiveDBRecords(std::string dataset, std::filesystem::path directory, Id stream, Id epoch, Id file,
                std::optional<Request> pending = {})
      : Provider(std::move(pending)),
        descriptor_{"hivedb-records", std::move(dataset), protocol_version, all_operations,
                    Persistence::local_commit},
        directory_(std::move(directory)), stream_(stream), epoch_(epoch), file_(file) {
    if (!directory_.is_absolute() || !stream || !epoch || !file)
      throw Error(Code::invalid, "absolute directory and nonzero store identifiers required");
  }
  [[nodiscard]] Descriptor describe() const override { return descriptor_; }

private:
  Descriptor descriptor_;
  std::filesystem::path directory_;
  Id stream_, epoch_, file_;

  [[nodiscard]] hivedb::RecordSnapshot snapshot(std::optional<hivedb::Digest> root = {}) const {
    hivedb::OpenOptions options;
    options.expected_file_id = file_;
    options.expected_root = root;
    hivedb::RecordSnapshot store(directory_, options);
    const auto &m = store.manifest();
    if (m.stream() != stream_ || m.epoch() != epoch_)
      throw Error(Code::stale, "foreign stream or epoch");
    if (store.size() != m.generation())
      throw Error(Code::unsupported, "expected one record per request");
    return store;
  }

  static Receipt convert(const hivedb::Receipt &r) {
    if (r.first_seq != r.last_seq || r.first_seq != r.generation)
      throw Error(Code::corrupt, "invalid singleton record receipt");
    return {r.request_id, r.first_seq, r.generation, hivedb::hex(r.root)};
  }

  static Observation decode(const hivedb::RecordSnapshot &store, const hivedb::Receipt &r) {
    auto receipt = convert(r);
    std::optional<Payload> payload;
    store.scan(
        [&](Id seq, const hivedb::Record &row) {
          if (seq != receipt.arrival || row.kind != hivedb::RecordKind::wide || !row.exchange_ns)
            throw Error(Code::unsupported, "expected a timestamped wide record");
          const auto wide = hivedb::decode_wide(row.payload);
          if (wide.width != 1)
            throw Error(Code::unsupported, "expected an SDV value record");
          const auto value = wide.at(1);
          if (value && value->size() > max_value_bytes)
            throw Error(Code::limit, "stored value exceeds SDV profile");
          payload = Payload{row.ingress_ns, *row.exchange_ns,
                            value ? std::optional<std::string>(*value) : std::nullopt};
        },
        receipt.arrival, receipt.arrival);
    if (!payload)
      throw Error(Code::corrupt, "record missing for committed request");
    return {std::move(receipt), std::move(*payload)};
  }

  std::optional<Observation> fetch(Id id, std::string_view head) override {
    return detail::native([&]() -> std::optional<Observation> {
      const auto store = snapshot(detail::digest(head));
      if (const auto r = store.resolve(id))
        return decode(store, *r);
      return std::nullopt;
    });
  }

  Receipt commit(const Request &request) override {
    return detail::native([&] {
      const auto parent = detail::digest(request.parent);
      (void)snapshot(); // Verify the host's store identity before opening the writer.
      const auto &p = request.payload;
      const hivedb::WideField field{1, p.value ? std::string_view(*p.value) : std::string_view{}};
      const auto bytes = hivedb::encode_wide(1, std::span{&field, p.value ? 1u : 0u});
      const hivedb::Record record{hivedb::RecordKind::wide, p.ingress_ns, p.exchange_ns, bytes};
      return convert(hivedb::append_records(directory_, file_, parent, request.request_id,
                                            std::span{&record, 1}));
    });
  }

  std::optional<Receipt> lookup(const Request &request) override {
    return detail::native([&]() -> std::optional<Receipt> {
      const auto parent = detail::digest(request.parent);
      const auto before = snapshot();
      // Resolve under the engine's lock. Do not report a miss during a transition.
      const auto receipt = hivedb::resolve_records(directory_, file_, request.request_id);
      const auto store = snapshot(before.manifest().root());
      if (store.resolve(request.request_id) != receipt)
        throw Error(Code::stale, "resolution disagrees with selected head");
      if (!receipt) {
        if (store.manifest().root() != parent)
          throw Error(Code::stale, "cannot confirm absence at a changed parent");
        return std::nullopt;
      }
      auto result = decode(store, *receipt);
      const auto generation = result.receipt.generation;
      const auto previous =
          generation == 1 ? hivedb::Digest{} : store.manifest().receipts()[generation - 2].root;
      if (previous != parent || result.payload != request.payload)
        throw Error(Code::conflict, "request content or parent has changed");
      return std::move(result.receipt);
    });
  }
};
} // namespace sdv::v1
