// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include "protocol.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <limits>
#include <new>
#include <set>

namespace sdv::protocol {
std::int64_t signed_decimal(std::string_view text) {
  std::int64_t value{};
  const auto end = text.data() + text.size();
  const auto result = std::from_chars(text.data(), end, value);
  require(result.ec == std::errc{} && result.ptr == end && std::to_string(value) == text,
          "invalid_input");
  return value;
}

void check_reference(std::string_view ref) {
  require(!ref.empty() && ref.size() <= 64 &&
              ref.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") ==
                  std::string_view::npos,
          "invalid_input");
}

Request binding(int argc, char **argv, int &offset) {
  using namespace std::literals;
  require(argc >= 10 && argv[2] == "--store-fd"sv && argv[4] == "--reference"sv &&
              argv[6] == "--manifest-sha256"sv && argv[8] == "--reader-sha256"sv,
          "invalid_input");
  const auto fd = decimal(argv[3]);
  require(fd >= 3 && fd <= std::numeric_limits<int>::max(), "denied");
  check_reference(argv[5]);
  require(digest(argv[7]) && digest(argv[9]), "invalid_input");
  require(std::string_view(argv[9]) == SDV_READER_SHA256, "reader_mismatch");
  Request request{static_cast<int>(fd), argv[5], argv[7], {}, argv[1]};
  offset = 10;
  if (argc > offset && argv[offset] == "--limits"sv) {
    require(argc >= offset + 4, "invalid_input");
    auto &l = request.limits;
    l.max_bytes = std::min(l.max_bytes, decimal(argv[11]));
    l.max_rows = std::min(l.max_rows, decimal(argv[12]));
    l.max_generations = std::min(l.max_generations, decimal(argv[13]));
    offset += 4;
  }
  return request;
}

void check_query(const Request &request) {
  if (request.operation == "snapshot.receipt")
    require(request.request_id != 0, "invalid_input");
  if (request.operation == "snapshot.scan")
    require(request.after <= request.known_through && request.first > 0 && request.first <= 128,
            "invalid_input");
}

Request parse(int argc, char **argv) {
  require(argc >= 2, "invalid_input");
  const std::string_view op = argv[1];
  require(op == "snapshot.verify" || op == "snapshot.inspect" || op == "snapshot.receipt" ||
              op == "snapshot.as-of" || op == "snapshot.scan" || op == "snapshot.session" ||
              op == "snapshot.follow",
          "unsupported");
  int offset{};
  auto request = binding(argc, argv, offset);
  auto take = [&](std::string_view name) {
    require(offset + 1 < argc && argv[offset] == name, "invalid_input");
    offset += 2;
    return std::string_view(argv[offset - 1]);
  };
  if (op == "snapshot.receipt") {
    request.request_id = decimal(take("--request-id"));
  } else if (op == "snapshot.as-of") {
    request.exchange_ns = signed_decimal(take("--exchange-ns"));
    request.known_through = decimal(take("--known-through"));
    if (offset < argc)
      request.max_age_ns = decimal(take("--max-age-ns"));
  } else if (op == "snapshot.scan") {
    request.after = decimal(take("--after"));
    request.known_through = decimal(take("--known-through"));
    request.first = decimal(take("--first"));
  }
  check_query(request);
  require(offset == argc, "invalid_input");
  return request;
}

// Framing is independent of libc read-ahead. EOF is valid between requests
// only. A partial request or protocol error ends the session.
std::optional<std::string> line(std::size_t max, std::FILE *input) {
  std::string text;
  while (true) {
    const auto ch = std::fgetc(input);
    if (ch == EOF) {
      require(!std::ferror(input), "io");
      require(text.empty(), "invalid_input");
      return std::nullopt;
    }
    if (ch == '\n')
      return text;
    require(text.size() < max, "capacity");
    text.push_back(static_cast<char>(ch));
  }
}

std::string_view take_field(std::string_view &text) {
  const auto pos = text.find(' ');
  require(pos != text.npos && pos != 0, "invalid_input");
  const auto value = text.substr(0, pos);
  text.remove_prefix(pos + 1);
  return value;
}

Request as_of(Request copy, std::string_view text) {
  copy.operation = "snapshot.as-of";
  copy.exchange_ns = signed_decimal(take_field(text));
  copy.known_through = decimal(take_field(text));
  if (text != "-")
    copy.max_age_ns = decimal(text);
  return copy;
}

int fail(const char *code) {
  std::printf("{\"verified\":false,\"error\":\"%s\"}\n", code);
  return 1;
}
std::string manifest(std::optional<std::uint64_t> length, std::FILE *input) {
  std::array<char, 2049> buffer{};
  if (length) {
    require(*length > 0, "invalid_input");
    require(*length < buffer.size(), "capacity");
  }
  const auto n = std::fread(buffer.data(), 1, length.value_or(buffer.size()), input);
  require(!std::ferror(input), "io");
  require(!length || n == *length, "invalid_input");
  require(n < buffer.size(), "capacity");
  return {buffer.data(), n};
}

void emit(const Binding &current, const Request &query) {
  const auto result = current.answer(query);
  require(std::puts(result.c_str()) >= 0 && std::fflush(stdout) == 0, "io");
}

void serve(Request request) {
  const bool follow = request.operation == "snapshot.follow";
  const bool session = follow || request.operation == "snapshot.session";
  std::optional<std::uint64_t> length;
  if (session) {
    const auto header = line(4);
    require(header.has_value(), "invalid_input");
    length = decimal(*header);
  }
  auto current = verify(request, manifest(length));
  emit(current, request);
  if (!session)
    return;
  std::set<std::string> used{request.reference};
  std::size_t count = 0;
  while (const auto next = line(follow ? 142 : 62)) {
    if (follow && next->starts_with("advance ")) {
      require(used.size() <= 32, "capacity");
      std::string_view frame(*next);
      frame.remove_prefix(8);
      auto candidate = request;
      candidate.operation = "snapshot.advance";
      candidate.reference = take_field(frame);
      candidate.manifest_sha256 = take_field(frame);
      check_reference(candidate.reference);
      require(digest(candidate.manifest_sha256), "invalid_input");
      require(used.insert(candidate.reference).second, "lineage_mismatch");
      current = verify(candidate, manifest(decimal(frame)), &current);
      request = std::move(candidate);
      count = 0;
      emit(current, request);
    } else {
      require(++count <= 4096 && next->size() <= 62, "capacity");
      emit(current, as_of(request, *next));
    }
  }
}
} // namespace sdv::protocol

int sdv::protocol::run_provider(int argc, char **argv) try {
  sdv::protocol::serve(sdv::protocol::parse(argc, argv));
  return 0;
} catch (const sdv::Failure &failure) {
  return fail(failure.code);
} catch (const hivedb::Error &error) {
  switch (error.code()) {
  case hivedb::Errc::unsupported_feature:
    return fail("unsupported");
  case hivedb::Errc::corrupt:
    return fail("corrupt");
  case hivedb::Errc::capacity:
    return fail("capacity");
  case hivedb::Errc::invalid_input:
    return fail("uncommitted_tail");
  default:
    return fail("io");
  }
} catch (const std::bad_alloc &) {
  return fail("capacity");
} catch (...) {
  return fail("internal");
}

int main(int argc, char **argv) { return sdv::protocol::run_provider(argc, argv); }
