// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <sdv/replay/cut.hpp>
#include <symphony/sbv/provider.h>

namespace sdv::replay {
// Delivers one admitted stream in arrival order. All pointers and reader tokens
// are borrowed only on the invoking thread during their synchronous callback.
using StrategyVisitor = std::function<void(const sbv_strategy_event_v1 &)>;
void visit_mbo(const Cut &cut, std::size_t source_index,
               const StrategyVisitor &visit);
} // namespace sdv::replay
