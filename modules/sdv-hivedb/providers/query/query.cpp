// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <hivedb/records.hpp>
#ifdef HIVEDB_QUERY_LAKE
#include <hivedb/lake.hpp>
#endif
#ifdef HIVEDB_QUERY_VECTORS
#include <hivedb/vectors.hpp>
#endif
#include <algorithm>
#include <array>
#include <cerrno>
#include <charconv>
#include <cmath>
#include <fcntl.h>
#include <iostream>
#include <limits>
#include <nlohmann/json.hpp>
#include <openssl/evp.h>
#include <set>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

namespace {
using Json = nlohmann::ordered_json;
using U = std::uint64_t;
using I = std::int64_t;
using Text = std::string_view;
using Args = std::span<char *>;
using std::to_string;
constexpr auto protocol = "hivedb.query/1";
constexpr std::size_t reply_limit = 262144;

void check(bool ok) {
  if (!ok)
    throw std::invalid_argument("query refused");
}

std::string bounded_read(int fd, std::size_t limit) {
  std::string bytes(limit + 1, '\0');
  std::size_t used = 0;
  for (;;) {
    const auto n = ::read(fd, bytes.data() + used, bytes.size() - used);
    if (n == -1 && errno == EINTR)
      continue;
    check(n >= 0);
    if (!n)
      break;
    used += static_cast<std::size_t>(n);
    check(used <= limit);
  }
  bytes.resize(used);
  return bytes;
}

std::string sha256(Text text) {
  hivedb::Digest out{};
  std::size_t len{};
  check(EVP_Q_digest(nullptr, "SHA256", nullptr, text.data(), text.size(), out.data(), &len) == 1 &&
        len == out.size());
  return hivedb::hex(out);
}

std::string bytes_hex(Text bytes) {
  check(bytes.size() <= 65536);
  constexpr char alphabet[] = "0123456789abcdef";
  std::string result;
  result.reserve(2 * bytes.size());
  for (const unsigned char c : bytes) {
    result += alphabet[c >> 4];
    result += alphabet[c & 15];
  }
  return result;
}

template <class T = U> T number(Text text) {
  T value{};
  auto [p, err] = std::from_chars(text.begin(), text.end(), value);
  check(err == std::errc{} && p == text.end() && to_string(value) == text);
  return value;
}
U positive(Text text) {
  U value = number(text);
  check(value != 0);
  return value;
}

Text split(Text &text, char delim) {
  const auto pos = text.find(delim);
  check(pos != Text::npos);
  Text field = text.substr(0, pos);
  text.remove_prefix(pos + 1);
  return field;
}

bool lower_hex(Text text, std::size_t length) {
  return text.size() == length && text.find_first_not_of("0123456789abcdef") == Text::npos;
}

void directory(const char *role) {
  struct stat st{};
  check(::lstat(role, &st) == 0 && S_ISDIR(st.st_mode));
}

// All views borrow from the single authenticated manifest buffer.
struct Grant {
  Text reference, root, vector_pin, lake_pin, kind, catalog;
  U file{}, generation{}, version{};
  explicit Grant(Text text) {
    auto line = [&](Text key) {
      check(text.starts_with(key));
      text.remove_prefix(key.size());
      return split(text, '\n');
    };
    check(line("protocol=") == protocol);
    reference = line("reference=");
    check(!reference.empty() && reference.size() <= 64 &&
          reference.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") == Text::npos);
    if (text.starts_with("records=")) {
      Text fields = line("records=");
      file = positive(split(fields, ':'));
      generation = positive(split(fields, ':'));
      root = fields;
      check(lower_hex(root, 64));
      directory("records");
    }
    if (text.starts_with("vectors=")) {
      vector_pin = line("vectors=");
      check(lower_hex(vector_pin, 64));
      directory("vectors");
    }
    if (text.starts_with("lake=")) {
      Text fields = line("lake=");
      version = positive(split(fields, ':'));
      lake_pin = split(fields, ':');
      kind = fields;
      check(lower_hex(lake_pin, 64) && (kind == "ticks" || kind == "records"));
      directory("lake");
    }
    if (text.starts_with("plugins=")) {
      catalog = line("plugins=");
      check(lower_hex(catalog, 64));
      directory("plugins");
    }
    check(text.empty() && (file || !vector_pin.empty() || version || !catalog.empty()));
  }
  Json capabilities() const {
    auto ops = Json::array({"capabilities"});
    if (file)
      ops.push_back("record");
#ifdef HIVEDB_QUERY_VECTORS
    if (!vector_pin.empty())
      ops.push_back("vector-search");
#endif
#ifdef HIVEDB_QUERY_LAKE
    if (version)
      ops.push_back("lake-scan");
#endif
    if (!catalog.empty())
      ops.push_back("plugins");
    return {{"operations", ops}};
  }
};

Json plugins(const Grant &g) {
  check(!g.catalog.empty());
  int fd = ::open("plugins/catalog.tsv", O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
  struct stat st{};
  check(fd >= 0 && ::fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_nlink == 1);
  const auto data = bounded_read(fd, 16384);
  ::close(fd);
  check(sha256(data) == g.catalog);
  std::set<Text> unique;
  auto components = Json::array();
  Text remaining = data;
  while (!remaining.empty()) {
    auto line = split(remaining, '\n');
    const auto name = split(line, '\t');
    check(components.size() < 128 && !name.empty() && name.size() <= 64 && name[0] >= 'a' &&
          name[0] <= 'z' &&
          name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_") == Text::npos &&
          unique.insert(name).second && lower_hex(line, 40));
    components.push_back({{"name", name}, {"revision", line}});
  }
  return {{"catalogSha256", g.catalog}, {"components", components}};
}

Json record(const Grant &g, U sequence, U position) {
  check(g.file != 0);
  hivedb::OpenOptions opts;
  opts.expected_file_id = g.file;
  opts.expected_root = hivedb::parse_digest(g.root);
  // RecordSnapshot verifies the logical history. Also refuse a valid prefix
  // followed by an unpublished tail in this closed copy.
  {
    const int fd = ::open("records/manifest.hive", O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    struct stat st{};
    check(fd >= 0 && ::fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_nlink == 1 &&
          st.st_size > 0 && static_cast<U>(st.st_size) <= opts.limits.max_bytes);
    auto image = bounded_read(fd, static_cast<std::size_t>(st.st_size));
    ::close(fd);
    check(image.size() == static_cast<std::size_t>(st.st_size));
    const auto exact = hivedb::decode_exact(
        {reinterpret_cast<const std::uint8_t *>(image.data()), image.size()}, opts);
    check(!exact.degraded() && exact.generation() == g.generation);
  }
  const hivedb::RecordSnapshot snapshot("records", opts);
  const auto &manifest = snapshot.manifest();
  check(g.generation == manifest.generation() && sequence <= snapshot.size());
  Json out;
  // Delay release until every object referenced by the manifest has verified.
  snapshot.scan([&](U seq, const hivedb::Record &r) {
    if (seq != sequence)
      return;
    U width{};
    std::optional<Text> value;
    Text state;
    if (r.kind == hivedb::RecordKind::fix) {
      check(!position);
      state = "fix";
      value = r.payload;
    } else {
      const auto wide = hivedb::decode_wide(r.payload);
      width = wide.width;
      check(position && position <= width);
      value = wide.at(position);
      state = !value ? "null" : value->empty() ? "empty" : "value";
    }
    out = {{"fileId", to_string(g.file)},
           {"generation", to_string(g.generation)},
           {"rootBlake3", g.root},
           {"sequence", to_string(sequence)},
           {"position", to_string(position)},
           {"width", to_string(width)},
           {"state", state},
           {"valueHex", value ? Json(bytes_hex(*value)) : Json(nullptr)}};
  });
  check(out.is_object());
  const auto rows = manifest.rows();
  // Manifest pairs encode the cumulative logical sequence at each batch end.
  for (const auto &r : manifest.receipts()) {
    if (static_cast<U>(rows[r.last_seq - 1].ingress_ns) < sequence)
      continue;
    const auto matched = snapshot.resolve(r.request_id);
    check(matched && matched->first_seq <= sequence && sequence <= matched->last_seq);
    out["requestId"] = to_string(matched->request_id);
    out["receiptGeneration"] = to_string(matched->generation);
    out["firstSeq"] = to_string(matched->first_seq);
    out["lastSeq"] = to_string(matched->last_seq);
    out["receiptRootBlake3"] = hivedb::hex(matched->root);
    return out;
  }
  throw std::invalid_argument("missing receipt");
}

#ifdef HIVEDB_QUERY_VECTORS
Json nearest(const Grant &g, Args a) {
  using namespace hivedb::vectors;
  check(!g.vector_pin.empty() && a.size() == 5);
  Text metric = a[0];
  Request q{};
  if (metric == "manhattan")
    q.metric = Metric::manhattan;
  else if (metric == "euclidean")
    q.metric = Metric::euclidean;
  else if (metric == "cosine")
    q.metric = Metric::cosine;
  else if (metric == "normalized")
    q.metric = Metric::normalized;
  else
    check(false);
  q.exchange_ns = number<I>(a[1]);
  q.known_through = positive(a[2]);
  q.limit = positive(a[3]);
  check(q.limit <= 32);
  Text point = a[4];
  check(!point.empty() && point.back() != ',' && point.size() <= 2687);
  while (!point.empty()) {
    auto cell = point.find(',') == Text::npos ? std::exchange(point, Text{}) : split(point, ',');
    const auto pos = positive(split(cell, '='));
    check(q.point.size() < 64 && (q.point.empty() || q.point.back().position < pos));
    q.point.push_back({pos, number<I>(cell)});
  }
  Index index("vectors", hivedb::parse_digest(g.vector_pin));
  check(q.known_through <= index.rows());
  const auto results = index.nearest(q);
  auto hits = Json::array();
  for (const auto &hit : results.hits) {
    check(std::isfinite(hit.distance) && hit.distance >= 0 && hit.last.global <= q.known_through);
    std::array<char, 64> buf{};
    const auto [ptr, ec] =
        std::to_chars(buf.data(), buf.data() + buf.size(), hit.distance == 0 ? 0.0 : hit.distance);
    check(ec == std::errc{});
    hits.push_back({{"first", to_string(hit.first.global)},
                    {"last", to_string(hit.last.global)},
                    {"distance", std::string(buf.data(), ptr)}});
  }
  return {{"pin", hivedb::hex(results.pin)}, {"hits", hits}};
}
#endif

#ifdef HIVEDB_QUERY_LAKE
Json lake_scan(const Grant &g, U first, U last) {
  check(g.version && last >= first && last - first < 128);
  const hivedb::lake::Pin pin{g.version, hivedb::parse_digest(g.lake_pin)};
  auto rows = Json::array();
  std::size_t total = 0;
  auto append = [&](U seq, Text bytes) {
    check(seq == first + rows.size() && seq <= last && !bytes.empty());
    total += bytes.size();
    check(total <= reply_limit / 2);
    rows.push_back({{"arrival", to_string(seq)}, {"dataHex", bytes_hex(bytes)}});
  };
  if (g.kind == "ticks") {
    hivedb::lake::scan_ticks(
        "lake", pin,
        [&](U seq, const hivedb::Row &r) {
          append(seq, to_string(r.arrival_seq) + "\t" + to_string(r.ingress_ns) + "\t" +
                          to_string(r.exchange_ns) + "\t" + to_string(r.value));
        },
        {first, last});
  } else {
    hivedb::lake::scan_records("lake", pin,
                               [&](U seq, const hivedb::Record &r) { append(seq, r.payload); },
                               {first, last});
  }
  check(rows.size() == last - first + 1);
  return {{"version", to_string(g.version)}, {"pin", g.lake_pin}, {"kind", g.kind}, {"rows", rows}};
}
#endif

Json execute(const Grant &g, Text op, Args args) {
  if (op == "capabilities" && args.empty())
    return g.capabilities();
  if (op == "plugins" && args.empty())
    return plugins(g);
  if (op == "record" && args.size() == 2)
    return record(g, positive(args[0]), number(args[1]));
#ifdef HIVEDB_QUERY_VECTORS
  if (op == "vector-search")
    return nearest(g, args);
#endif
#ifdef HIVEDB_QUERY_LAKE
  if (op == "lake-scan" && args.size() == 2)
    return lake_scan(g, positive(args[0]), positive(args[1]));
#endif
  throw std::invalid_argument("unsupported operation");
}

std::string run(int argc, char **argv) {
  check(argc >= 6 && argc <= 11 && Text(argv[2]) == "--store-fd" &&
        Text(argv[4]) == "--manifest-sha256");
  const int fd = number<int>(argv[3]);
  check(fd >= 3 && ::fchdir(fd) == 0);
  const std::string bytes = bounded_read(STDIN_FILENO, 8192);
  const std::string hash = sha256(bytes);
  check(hash == argv[5]);
  const Grant grant(bytes);
  const Args args(argv + 6, static_cast<std::size_t>(argc - 6));
  const auto result = execute(grant, argv[1], args);
  Json response = {{"protocol", protocol},
                   {"reference", grant.reference},
                   {"manifestSha256", hash},
                   {"operation", argv[1]},
                   {"args", std::vector<std::string>(args.begin(), args.end())},
                   {"result", result}};
  auto line = response.dump() + "\n";
  check(line.size() <= reply_limit);
  return line;
}
} // namespace

int hive_query_main(int argc, char **argv) {
  try {
    const auto line = run(argc, argv);
    std::cout << line << std::flush;
    return std::cout ? 0 : 1;
  } catch (...) {
    std::cerr << "HiveDB query refused\n";
    return 1;
  }
}
