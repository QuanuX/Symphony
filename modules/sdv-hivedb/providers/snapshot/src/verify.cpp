// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include "verify.hpp"

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <fcntl.h>
#include <memory>
#include <openssl/evp.h>
#include <sstream>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

namespace sdv {
using U = std::uint64_t;
using Text = std::string_view;

U decimal(Text text) {
  require(!text.empty() && (text.size() == 1 || text.front() != '0'), "invalid_input");
  U value{};
  const auto end = text.data() + text.size();
  const auto result = std::from_chars(text.data(), end, value);
  require(result.ec == std::errc{} && result.ptr == end, "invalid_input");
  return value;
}

bool digest(Text text) {
  return text.size() == 64 && text.find_first_not_of("0123456789abcdef") == Text::npos;
}

namespace {
std::string sha256(const void *data, std::size_t size) {
  hivedb::Digest hash{};
  std::size_t length{};
  require(EVP_Q_digest(nullptr, "SHA256", nullptr, data, size, hash.data(), &length) == 1 &&
              length == hash.size(),
          "internal");
  return hivedb::hex(hash);
}

struct Pins {
  U stream, epoch, file_id, generation, bytes, rows;
  Text image, root, logical;
};

Pins parse_manifest(const Request &request, Text text) {
  require(sha256(text.data(), text.size()) == request.manifest_sha256, "manifest_mismatch");
  auto take = [&](Text prefix) {
    require(text.starts_with(prefix), "invalid_input");
    text.remove_prefix(prefix.size());
    const auto end = text.find('\n');
    require(end != Text::npos, "invalid_input");
    const auto field = text.substr(0, end);
    text.remove_prefix(end + 1);
    return field;
  };
  require(take("protocol=") == "sdv.hivedb.snapshot/1", "unsupported");
  require(take("reference=") == request.reference, "reference_mismatch");
  require(take("role=") == "hivedb.d02.ticks", "unsupported");
  Pins pins{decimal(take("stream=")),     decimal(take("epoch=")), decimal(take("file_id=")),
            decimal(take("generation=")), decimal(take("bytes=")), decimal(take("rows=")),
            take("image_sha256="),        take("root_blake3="),    take("logical_blake3=")};
  require(text.empty() && pins.stream && pins.epoch && pins.file_id && digest(pins.image) &&
              digest(pins.root) && digest(pins.logical),
          "invalid_input");
  const auto &limits = request.limits;
  require(pins.bytes <= limits.max_bytes && pins.rows <= limits.max_rows &&
              pins.generation <= limits.max_generations,
          "capacity");
  return pins;
}

struct File {
  explicit File(int fd) : fd(fd) {}
  File(const File &) = delete;
  File &operator=(const File &) = delete;
  ~File() {
    if (fd >= 0)
      ::close(fd);
  }
  int fd;
};

bool same_time(timespec a, timespec b) { return a.tv_sec == b.tv_sec && a.tv_nsec == b.tv_nsec; }

bool unchanged(const struct stat &a, const struct stat &b) {
#ifdef __APPLE__
  const bool times =
      same_time(a.st_mtimespec, b.st_mtimespec) && same_time(a.st_ctimespec, b.st_ctimespec);
#else
  const bool times = same_time(a.st_mtim, b.st_mtim) && same_time(a.st_ctim, b.st_ctim);
#endif
  return times && a.st_dev == b.st_dev && a.st_ino == b.st_ino && a.st_size == b.st_size &&
         a.st_mode == b.st_mode && a.st_nlink == b.st_nlink;
}

[[noreturn]] void access_failure() {
  throw Failure{errno == EACCES || errno == EPERM || errno == ELOOP ? "denied" : "io"};
}

void write_row(std::ostream &out, const hivedb::Row &row) {
  out << R"({"arrival_seq":")" << row.arrival_seq << R"(","ingress_ns":")" << row.ingress_ns
      << R"(","exchange_ns":")" << row.exchange_ns << R"(","value":")" << row.value << R"("})";
}

void query(std::ostream &out, const Request &req, const Binding &binding) {
  const auto &snapshot = binding.snapshot;
  require(req.known_through <= snapshot.rows().size(), "invalid_input");
  if (req.operation == "snapshot.receipt") {
    out << R"(,"request_id":")" << req.request_id << R"(","receipt":)";
    if (const auto r = snapshot.resolve(req.request_id)) {
      out << R"({"request_id":")" << r->request_id << R"(","generation":")" << r->generation
          << R"(","first_seq":")" << r->first_seq << R"(","last_seq":")" << r->last_seq
          << R"(","root_blake3":")" << hivedb::hex(r->root) << R"("})";
    } else {
      out << "null";
    }
  } else if (req.operation == "snapshot.as-of") {
    out << R"(,"exchange_ns":")" << req.exchange_ns << R"(","known_through":")" << req.known_through
        << '"';
    if (req.max_age_ns)
      out << R"(,"max_age_ns":")" << *req.max_age_ns << '"';
    out << R"(,"row":)";
    const auto row =
        snapshot.as_of(req.exchange_ns, req.known_through, req.max_age_ns);
    if (row)
      write_row(out, *row);
    else
      out << "null";
  } else if (req.operation == "snapshot.scan") {
    // D02 arrival sequences are one-based and contiguous. Slice the verified span
    // directly, without allocating an unbounded filtered or sorted copy.
    const auto remaining = req.known_through - req.after;
    const auto rows = snapshot.rows().subspan(req.after, std::min(remaining, req.first));
    out << R"(,"after":")" << req.after << R"(","known_through":")" << req.known_through
        << R"(","first":")" << req.first << R"(","items":[)";
    for (std::size_t i = 0; i < rows.size(); ++i) {
      if (i)
        out << ',';
      write_row(out, rows[i]);
    }
    out << R"(],"has_more":)" << (remaining > rows.size() ? "true" : "false");
  }
}

} // namespace

// Results are serialized only after matching the entire independently pinned image.
// All output strings are constants, checked hex, decimal or the restricted reference.
std::string Binding::answer(const Request &request) const {
  recheck();
  std::ostringstream out;
  out << R"({"verified":true,"operation":")" << request.operation
      << R"(","protocol":"sdv.hivedb.snapshot/1")"
      << R"(,"provider":"sdv-hivedb","provider_version":"0.2.0","reader_version":"0.1.0")"
      << R"(,"reader_sha256":")" << SDV_READER_SHA256 << R"(","reference":")" << request.reference
      << R"(","manifest_sha256":")" << request.manifest_sha256
      << R"(","role":"hivedb.d02.ticks","stream":")" << snapshot.stream() << R"(","epoch":")"
      << snapshot.epoch() << R"(","file_id":")" << snapshot.file_id() << R"(","generation":")"
      << snapshot.generation() << R"(","bytes":")" << bytes << R"(","rows":")"
      << snapshot.rows().size() << R"(","image_sha256":")" << image << R"(","root_blake3":")"
      << hivedb::hex(snapshot.root()) << R"(","logical_blake3":")"
      << hivedb::hex(snapshot.logical_digest()) << '"';
  if (!snapshot.rows().empty())
    out << R"(,"first_arrival":")" << snapshot.rows().front().arrival_seq << R"(","last_arrival":")"
        << snapshot.rows().back().arrival_seq << '"';
  query(out, request, *this);
  out << '}';
  require(out.good(), "internal");
  require(out.tellp() <= 32767, "capacity");
  recheck();
  return out.str();
}



Binding verify(const Request &request, Text manifest, const Binding *prior) {
  if (prior)
    prior->recheck();
  const auto pins = parse_manifest(request, manifest);
  const int dir = request.store_fd;
  struct stat store{}, initial{};
  require(::fstat(dir, &store) == 0 && S_ISDIR(store.st_mode), "denied");
  // The host delegates an already-open directory. No user path or intermediate lookup.
  const auto name = std::string(request.reference) + ".hive";
  if (::fstatat(dir, name.c_str(), &initial, AT_SYMLINK_NOFOLLOW) != 0)
    access_failure();
  require(S_ISREG(initial.st_mode) && initial.st_dev == store.st_dev && initial.st_nlink == 1 &&
              !(initial.st_mode & (S_IWUSR | S_IWGRP | S_IWOTH)),
          "denied");
  auto file = std::make_shared<File>(-1);
  file->fd = ::openat(dir, name.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC | O_NOCTTY);
  if (file->fd < 0)
    access_failure();
  while (::flock(file->fd, LOCK_SH | LOCK_NB) != 0) {
    if (errno != EINTR)
      throw Failure{errno == EWOULDBLOCK ? "busy" : "io"};
  }
  auto recheck = [dir, name, initial, file] {
    struct stat opened{}, named{};
    require(::fstat(file->fd, &opened) == 0 && unchanged(initial, opened) &&
                ::fstatat(dir, name.c_str(), &named, AT_SYMLINK_NOFOLLOW) == 0 &&
                unchanged(initial, named),
            "changed");
  };
  recheck();
  require(initial.st_size >= 0 && static_cast<U>(initial.st_size) <= request.limits.max_bytes,
          "capacity");
  require(static_cast<U>(initial.st_size) == pins.bytes, "image_mismatch");
  std::vector<std::uint8_t> image(static_cast<std::size_t>(pins.bytes));
  std::size_t at = 0;
  while (at < image.size()) {
    auto n = ::pread(file->fd, image.data() + at, image.size() - at, static_cast<off_t>(at));
    if (n < 0 && errno == EINTR)
      continue;
    require(n > 0, "io");
    at += static_cast<std::size_t>(n);
  }
  require(sha256(image.data(), image.size()) == pins.image, "image_mismatch");
  hivedb::OpenOptions options;
  options.limits = request.limits;
  auto snapshot = hivedb::decode_exact(image, options);
  require(snapshot.version() == 2, "unsupported");
  require(!snapshot.degraded(), "degraded");
  require(snapshot.stream() == pins.stream && snapshot.epoch() == pins.epoch &&
              snapshot.file_id() == pins.file_id && snapshot.generation() == pins.generation &&
              snapshot.rows().size() == pins.rows && hivedb::hex(snapshot.root()) == pins.root &&
              hivedb::hex(snapshot.logical_digest()) == pins.logical,
          "snapshot_mismatch");
  // A higher generation alone does not rule out a valid but divergent branch.
  // Keep both locks until the full prior history has been compared.
  if (prior) {
    const auto &old = prior->snapshot;
    const auto extends = [](auto before, auto after) {
      return after.size() > before.size() && std::ranges::equal(before, after.first(before.size()));
    };
    require(snapshot.stream() == old.stream() && snapshot.epoch() == old.epoch() &&
                snapshot.file_id() == old.file_id() && snapshot.generation() > old.generation() &&
                extends(old.receipts(), snapshot.receipts()) &&
                extends(old.rows(), snapshot.rows()),
            "lineage_mismatch");
    prior->recheck();
  }
  recheck();
  return {std::move(snapshot), std::move(recheck), pins.bytes, std::string(pins.image)};
}
} // namespace sdv
