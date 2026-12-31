// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "verify.hpp"
#include <cstdio>

namespace sdv::protocol {
// The launching host supplies directory authority and query limits.
int run_provider(int argc, char **argv);
void check_reference(std::string_view ref);
Request binding(int argc, char **argv, int &offset);
std::optional<std::string> line(std::size_t max, std::FILE *input = stdin);
std::string_view take_field(std::string_view &text);
std::string manifest(std::optional<std::uint64_t> length, std::FILE *input = stdin);
void check_query(const Request &request);
Request as_of(Request copy, std::string_view text);
void emit(const Binding &current, const Request &query);
} // namespace sdv::protocol
