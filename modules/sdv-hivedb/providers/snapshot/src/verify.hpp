// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <functional>
#include <hivedb/reader.hpp>
#include <string>
#include <string_view>

#if !defined(HIVEDB_READER_ONLY) || HIVEDB_READER_ONLY != 1
#error "SDV requires the independent HiveDB reader installation"
#endif

namespace sdv {
// Only constant, public reason codes may cross the process boundary.
struct Failure {
  const char *code;
};

struct Request {
  int store_fd;
  std::string reference;
  std::string manifest_sha256;
  hivedb::Limits limits;
  std::string_view operation;
  std::uint64_t request_id{}, known_through{}, after{}, first{};
  std::int64_t exchange_ns{};
  std::optional<std::uint64_t> max_age_ns{};
};

inline void require(bool ok, const char *code) {
  if (!ok)
    throw Failure{code};
}

std::uint64_t decimal(std::string_view text);
bool digest(std::string_view text);
struct Binding {
  hivedb::Snapshot snapshot;
  std::function<void()> recheck;
  std::uint64_t bytes;
  std::string image;
  std::string answer(const Request &request) const;
};
Binding verify(const Request &request, std::string_view manifest, const Binding *prior = nullptr);
} // namespace sdv
