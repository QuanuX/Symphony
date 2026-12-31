// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <sdv/provider.hpp>
#include <hivedb/records.hpp>
#include <filesystem>
#include <fstream>
#include <span>
#include <vector>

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
  friend class HiveDBReadPair;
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

// A host-selected pair of closed D02 copies at one authenticated receipt.
// Only the const session is exposed. The binding can never acquire a writer.
class HiveDBReadPair final : private Provider {
public:
  enum class Route { primary, standby, failed };

  HiveDBReadPair(std::string dataset, std::filesystem::path primary, std::filesystem::path standby,
                 Id stream, Id epoch, Id file, Receipt head, std::string principal,
                 Policy primary_policy, Policy standby_policy)
      : primary_(dataset, std::move(primary), stream, epoch, file),
        standby_(std::move(dataset), std::move(standby), stream, epoch, file),
        head_(std::move(head)), principal_(std::move(principal)),
        standby_policy_(std::move(standby_policy)),
        session_(*this, principal_, std::move(primary_policy)) {
    if (!standby_policy_)
      throw Error(Code::denied, "explicit standby policy required");
    const auto valid_path = [](const std::filesystem::path &p) {
      return p.has_filename() && p.lexically_normal() == p &&
             p.native().find(std::filesystem::path::value_type{}) == p.native().npos;
    };
    if (!valid_path(primary_.directory_) || !valid_path(standby_.directory_) ||
        primary_.directory_ == standby_.directory_ ||
        !head_.request_id || !head_.arrival || head_.generation != head_.arrival ||
        !detail::token(head_.root))
      throw Error(Code::invalid, "distinct paths and an exact singleton head required");
    (void)detail::native([&] { return detail::digest(head_.root); });
  }

  [[nodiscard]] const Session &session() const & noexcept { return session_; }
  const Session &session() const && = delete;
  [[nodiscard]] Route route() const noexcept { return route_; }

private:
  HiveDBRecords primary_, standby_;
  Receipt head_;
  std::string principal_;
  Policy standby_policy_;
  Route route_ = Route::primary;
  bool admitted_ = false;
  Session session_;

  Descriptor describe() const override {
    auto d = primary_.describe();
    d.operations = read_only;
    return d;
  }

  // Only absence of the entire directory *before* opening the primary is
  // eligible. A partial directory, symlink or other I/O error is terminal.
  static bool absent(const std::filesystem::path &path) {
    std::error_code ec;
    const auto status = std::filesystem::symlink_status(path, ec);
    if (ec == std::errc::no_such_file_or_directory)
      return true;
    if (ec || !std::filesystem::is_directory(status))
      throw Error(Code::unavailable, "invalid record directory");
    return false;
  }

  // Verify every referenced object before the first disclosure on a route.
  // RecordSnapshot alone also accepts active stores with an unpublished tail.
  void admit(const HiveDBRecords &binding, const hivedb::RecordSnapshot &store) const {
    namespace fs = std::filesystem;
    const auto path = binding.directory_ / "manifest.hive";
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(path, ec)) || ec ||
        fs::hard_link_count(path, ec) != 1 || ec)
      throw Error(Code::unavailable, "expected an unaliased manifest");
    const auto size = fs::file_size(path, ec);
    if (ec || !size || size > hivedb::Limits{}.max_bytes)
      throw Error(Code::limit, "invalid manifest size");
    std::ifstream input(path, std::ios::binary);
    std::vector<std::uint8_t> image(static_cast<std::size_t>(size));
    if (!input.read(reinterpret_cast<char *>(image.data()), static_cast<std::streamsize>(size)) ||
        input.peek() != std::char_traits<char>::eof() || input.bad())
      throw Error(Code::unavailable, "unstable record manifest");
    hivedb::OpenOptions options;
    options.expected_file_id = binding.file_;
    options.expected_root = store.manifest().root();
    const auto exact = hivedb::decode_exact(image, options);
    if (exact.degraded() || exact.generation() != head_.generation)
      throw Error(Code::corrupt, "incomplete record manifest");
    const auto last = store.resolve(head_.request_id);
    if (!last || HiveDBRecords::convert(*last) != head_)
      throw Error(Code::stale, "head receipt mismatch");
    std::size_t budget = 64U << 20;
    Id seen = 0;
    store.scan([&](Id seq, const hivedb::Record &row) {
      if (seq != ++seen || row.kind != hivedb::RecordKind::wide || !row.exchange_ns)
        throw Error(Code::corrupt, "invalid record prefix");
      if (row.payload.size() > budget)
        throw Error(Code::limit, "record prefix exceeds admission budget");
      budget -= row.payload.size();
      const auto wide = hivedb::decode_wide(row.payload);
      if (wide.width != 1 || wide.at(1).value_or(std::string_view{}).size() > max_value_bytes)
        throw Error(Code::unsupported, "expected an SDV record prefix");
    });
    if (seen != head_.generation)
      throw Error(Code::stale, "incomplete record prefix");
  }

  std::optional<Observation> fetch(Id id, std::string_view head) override {
    // Session has already rechecked the primary authority, even on standby.
    if (head != head_.root)
      throw Error(Code::stale, "read outside the selected receipt");
    if (route_ == Route::failed)
      throw Error(Code::unavailable, "failed binding requires explicit reselection");
    try {
      if (route_ == Route::primary && absent(primary_.directory_)) {
        route_ = Route::standby;
        admitted_ = false;
      }
      if (route_ == Route::standby &&
          !standby_policy_({session_.descriptor(), principal_, Operation::read, id, head}))
        throw Error(Code::denied, "standby read denied");
      const auto &binding = route_ == Route::primary ? primary_ : standby_;
      return detail::native([&]() -> std::optional<Observation> {
        const auto store = binding.snapshot(detail::digest(head_.root));
        if (store.manifest().version() != 2 || store.manifest().degraded() ||
            store.size() != head_.generation)
          throw Error(Code::corrupt, "expected the selected healthy D02 head");
        if (!admitted_) {
          admit(binding, store);
          admitted_ = true;
        }
        if (const auto receipt = store.resolve(id))
          return HiveDBRecords::decode(store, *receipt);
        return std::nullopt;
      });
    } catch (...) {
      route_ = Route::failed;
      throw;
    }
  }
};
} // namespace sdv::v1
