// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
// Disposable qualification input only. Feed the resulting file through the
// installed SBV launch boundary to qualify dataset admission and execution.
#include <sdv/hivedb.hpp>
#include <sdv/replay/sbv.hpp>
#include <sdv/replay/sdk.hpp>
#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <unistd.h>

namespace {
namespace fs = std::filesystem;
namespace v = sdv::v1;
namespace r = sdv::replay;
using Ids = std::vector<v::Id>;
constexpr std::size_t header = 360, width = 56, events = 15;
constexpr std::size_t bytes = header + events * width;
// Derived independently from the attributed DBN v3 seed and the event table
// in tests/sbv-launch-boundary/fixture.cpp. No caller-supplied expectation.
constexpr std::string_view expected =
    "5713e6d063a7c899cd2cf8a0d3b1da3ea9186e91cda9da33e96d667ddc709f12";

void require(bool condition, const char *detail) {
  if (!condition)
    throw std::runtime_error(detail);
}

template <typename F> void reject(F attempt) {
  try {
    attempt();
  } catch (const std::invalid_argument &) {
    return;
  }
  throw std::runtime_error("invalid evidence was accepted");
}

std::string sha256(std::string_view data) {
  std::array<unsigned char, EVP_MAX_MD_SIZE> hash{};
  unsigned int len{};
  require(EVP_Digest(data.data(), data.size(), hash.data(), &len,
                     EVP_sha256(), nullptr) == 1 && len == 32,
          "could not compute dataset digest");
  constexpr std::string_view digits = "0123456789abcdef";
  std::string out;
  for (unsigned int i = 0; i < len; ++i) {
    out += digits[hash[i] >> 4];
    out += digits[hash[i] & 15];
  }
  return out;
}

std::string load(const fs::path &file) {
  require(fs::is_regular_file(fs::symlink_status(file)) &&
              fs::file_size(file) == bytes,
          "expected a regular 1,200-byte launch dataset");
  std::ifstream in(file, std::ios::binary);
  std::string body(bytes, 0);
  require(in.read(body.data(), bytes) && in.peek() == EOF &&
              sha256(body) == expected,
          "launch fixture differs");
  return body;
}

void create(const fs::path &file, const std::string &body) {
  const int fd = ::open(file.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
  require(fd != -1, "expected a new output file");
  const auto n = ::write(fd, body.data(), body.size());
  const int closed = ::close(fd);
  require(n == static_cast<ssize_t>(body.size()) && !closed, "output failed");
}

std::int64_t clock_ns(std::string_view row, std::size_t offset) {
  std::uint64_t value{};
  for (unsigned i = 0; i < 8; ++i)
    value |= std::uint64_t{static_cast<unsigned char>(row.at(offset + i))}
             << (8 * i);
  require(value && value <= INT64_MAX, "invalid fixture timestamp");
  return static_cast<std::int64_t>(value);
}

// Retain expectations from the original bytes and the returned receipts.
// Verify the reopened store against these independently of the read path.
struct Stream {
  fs::path directory;
  v::Id stream;
  r::Source intent;
  Ids ids;
  v::Receipt head{};

  Stream(fs::path dir, v::Id id, std::string name)
      : directory(std::move(dir)), stream(id),
        intent{"hivedb-records", std::move(name), {}, 0, true, {}} {
    hivedb::create_records(directory, stream, 1, stream);
  }

  void capture(const std::vector<v::Payload> &records) {
    v::HiveDBRecords store(intent.dataset, directory, stream, 1, stream);
    v::Session writer(store, "fixture", [](const v::Access &a) {
      return a.operation == v::Operation::append;
    });
    for (const auto &p : records) {
      const auto id = static_cast<v::Id>(ids.size() + 1);
      const auto rec = writer.append({id, intent.snapshot, p});
      require(rec.request_id == id && rec.arrival == id && rec.generation == id,
              "receipt order differs");
      head = rec;
      intent.snapshot = rec.root;
      intent.rows.push_back(
          {id, id, id, rec.root, p.ingress_ns, p.exchange_ns, p.value});
      ids.push_back(id);
    }
    intent.known_through = ids.size();
  }

  r::Source read(std::size_t count) const {
    require(count > 0 && count <= ids.size(), "invalid fixture frontier");
    v::HiveDBRecords store(intent.dataset, directory, stream, 1, stream);
    v::Session reader(store, "study", [&](const v::Access &a) {
      return a.operation == v::Operation::read &&
             a.expected_head == intent.snapshot && a.request_id <= count;
    });
    if (count < ids.size()) {
      bool denied = false;
      try {
        (void)reader.read(ids.at(count), intent.snapshot);
      } catch (const v::Error &e) {
        denied = e.code() == v::Code::denied;
      }
      require(denied, "reader obtained a future arrival");
      auto swapped = ids;
      swapped.resize(count);
      require(swapped.size() >= 2, "reordering requires two admitted rows");
      std::swap(swapped[0], swapped[1]);
      reject([&] { r::read_prefix(reader, intent.snapshot, swapped, true); });
    }
    return r::read_prefix(reader, intent.snapshot,
                          std::span<const v::Id>(ids).first(count), true);
  }
};

void run(const fs::path &input, const fs::path &output, const fs::path &work) {
  const auto dbn = load(input);
  require(work.is_absolute() && fs::create_directory(work),
          "select a new private evidence directory");
  Stream meta(work / "metadata", 101, "launch-header");
  Stream feed(work / "events", 102, "launch-mbo");
  std::vector<v::Payload> rows;
  for (std::size_t i = 0; i != events; ++i) {
    auto row = dbn.substr(header + width * i, width);
    rows.push_back({clock_ns(row, 40), clock_ns(row, 8), std::move(row)});
  }
  // The envelope has no MBO timestamp. Use the fixture's first clock as
  // synthetic metadata availability and keep the envelope bytes unchanged.
  meta.capture({{rows.front().ingress_ns, rows.front().exchange_ns,
                 dbn.substr(0, header)}});
  const auto horizon = rows.back().exchange_ns;
  // A distinct sixteenth trade predates the decision by exchange clock but
  // arrived afterwards. Sorting only on exchange time would leak this row.
  auto late = *rows.back().value;
  late.replace(8, 8, rows.at(3).value->substr(8, 8));
  late[52] = static_cast<char>(events);
  const auto later = rows.back().ingress_ns + 100;
  for (unsigned i = 0; i != 8; ++i)
    late[40 + i] = static_cast<char>((later >> (i * 8)) & 255);
  rows.push_back({later, clock_ns(late, 8), late});
  feed.capture(rows);

  auto admitted = feed.intent;
  admitted.known_through = events;
  admitted.rows.resize(events);
  const auto seal = r::Cut::seal(horizon, std::array{meta.intent, admitted});
  // Separate stores use the same stream identity and independent writes.
  // Acquire the first receipt from primary, then remove that whole path.
  // Reread the complete pinned prefix on standby before exposing any DBN.
  Stream replica(work / "standby", feed.stream, feed.intent.dataset);
  replica.capture(rows);
  require(replica.head == feed.head, "replica head mismatch");
  const auto authorized = [&](const v::Access &a) {
    return a.operation == v::Operation::read && a.principal == "study" &&
           a.expected_head == feed.head.root && a.request_id <= events;
  };
  v::HiveDBReadPair pair(feed.intent.dataset, feed.directory, replica.directory,
                         feed.stream, 1, feed.stream, feed.head, "study",
                         authorized, authorized);
  const auto original = feed.read(events);
  require(pair.session().read(1, feed.head.root).has_value() &&
              pair.route() == v::HiveDBReadPair::Route::primary,
          "primary could not verify the requested record");
  fs::rename(feed.directory, work / "unavailable");
  auto sources = std::array{meta.read(1), r::read_prefix(
      pair.session(), feed.head.root, std::span(feed.ids).first(events), true)};
  require(pair.route() == v::HiveDBReadPair::Route::standby &&
              original.rows == sources[1].rows,
          "standby changed the historical prefix");
  const auto cut = r::Cut::verify(horizon, sources, seal);
  auto expanded = std::array{sources[0], replica.read(events + 1)};
  const auto full = r::Cut::verify(
      horizon, expanded, r::Cut::seal(horizon, std::array{meta.intent, feed.intent}));
  require(full.visible().size() == 2 && cut.visible().size() == 2 &&
              full.visible()[1].rows.size() == events + 1 &&
              cut.visible()[1].rows.size() == events,
          "unexpected source or arrival count");
  const auto &last = full.visible()[1].rows.back();
  require(last.value == late &&
              last.exchange_ns < horizon && last.ingress_ns > horizon,
          "late trade was not observable at the later frontier");
  reject([&] { r::Cut::verify(horizon, expanded, seal); });
  auto changed = sources;
  changed[0].rows.front().value->at(6) ^= 1;
  reject([&] { r::Cut::verify(horizon, changed, seal); });
  changed = sources;
  changed[1].rows.back().value->at(24) ^= 1;
  reject([&] { r::Cut::verify(horizon, changed, seal); });
  const auto clipped = r::Cut::verify(
      horizon - 1, sources, r::Cut::seal(horizon - 1, sources));
  std::size_t delivered{};
  reject([&] { r::visit_mbo(clipped, 1, [&](const auto &) { ++delivered; }); });
  require(delivered == 0, "partial prefix reached SBV");

  std::string restored = cut.visible()[0].rows.at(0).value.value();
  r::visit_mbo(cut, 1, [&](const sbv_strategy_event_v1 &call) {
    const auto &event = *call.event;
    const auto &prefix = *call.prefix;
    const auto &row = cut.visible()[1].rows.at(delivered);
    require(event.source_ordinal == delivered && event.sequence == delivered &&
                event.instrument_id == 5482 &&
                event.ts_recv == static_cast<std::uint64_t>(row.ingress_ns) &&
                prefix.end_ordinal_exclusive == delivered + 1,
            "MBO projection differs");
    auto out = event;
    require(prefix.read(prefix.token, delivered, &out) == SBV_PROVIDER_OK &&
                out.source_ordinal == delivered &&
                prefix.read(prefix.token, delivered + 1, &out) ==
                    SBV_PROVIDER_INVALID_INPUT,
            "strategy prefix crossed its frontier");
    restored += row.value.value();
    ++delivered;
  });
  require(delivered == events && restored == dbn && sha256(restored) == expected,
          "restored launch data differs");
  create(output, restored);
  require(load(output) == restored, "published dataset differs");
  std::cout << "{\"format_version\":1,\"read_route\":\"standby\",\"source_sha256\":\"" << expected
            << "\",\"cut_sha256\":\"" << cut.digest()
            << "\",\"expanded_cut_sha256\":\"" << full.digest()
            << "\",\"metadata_root\":\"" << meta.intent.snapshot
            << "\",\"event_root\":\"" << feed.intent.snapshot
            << "\",\"exchange_ns\":\"" << horizon
            << "\",\"captured_events\":" << events + 1
            << ",\"known_through\":" << events
            << ",\"delivered_events\":" << delivered
            << ",\"rejected_future_reads\":" << delivered
            << ",\"output_bytes\":" << restored.size() << "}\n";
}
} // namespace

int main(int argc, char **argv) {
  if (argc != 4) {
    std::cerr << "Usage: sdv-sbv-bridge ORIGINAL_DBN NEW_DBN NEW_ABSOLUTE_WORK\n";
    return 2;
  }
  try {
    run(argv[1], argv[2], argv[3]);
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "SDV launch fixture failed: " << e.what() << '\n';
    return 1;
  }
}
