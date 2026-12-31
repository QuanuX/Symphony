// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <array>
#include <iostream>
#include <sdv/replay/cut.hpp>
#include <stdexcept>
using namespace sdv::replay;

// Synthetic receipt IDs and code/config/state digests for an offline example.
int main() {
  std::array feeds{Source{"example",
                          "quotes",
                          "quotes:2",
                          1,
                          true,
                          {{81, 1, 1, "quote:A", 82, 78, "+00100.00012300"}}},
                   Source{"example",
                          "risk",
                          "risk:1",
                          1,
                          true,
                          {{21, 1, 1, "risk:A", 83, 81, "OPEN"}}}};
  const auto seal = Cut::seal(85, feeds);
  const auto at_decision = Cut::verify(85, feeds, seal);
  Decision d{"order-7",
             std::string(64, 'a'),
             std::string(64, 'b'),
             std::string(64, 'c'),
             {},
             "BUY"};
  const auto evidence = bind_decision(at_decision, d);
  // A quote stamped at 80 arrived at 91. Advancing only the quote frontier
  // creates a second replay without mutating the original decision.
  feeds[0].rows.push_back(
      {82, 2, 2, "quote:B", 91, 80, "100.000122999999999999999"});
  feeds[0].known_through = 2;
  const auto later = Cut::verify(85, feeds, Cut::seal(85, feeds));
  const auto diff = first_divergence(at_decision, d, later, d);
  if (!diff || diff->kind != Difference::frontier || diff->source_index != 0 ||
      diff->arrival != 2 || at_decision.visible()[0].rows.size() != 1 ||
      evidence != bind_decision(at_decision, d))
    throw std::runtime_error("replay mismatch");
  std::cout << "Decision at 85 saw "
            << *at_decision.visible()[0].rows.front().value << "\n"
            << "Later replay sees " << *later.visible()[0].rows.back().value
            << "\n"
            << "First difference at quotes arrival " << *diff->arrival << "\n"
            << "Decision SHA-256 " << evidence << "\n";
}
