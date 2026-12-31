// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include "check.hpp"
#include <array>
#include <sdv/replay/cut.hpp>
using namespace sdv::replay;

int main() {
  std::array single{Source{"p",
                           "d",
                           "s",
                           1,
                           true,
                           {{9, 1, 1, "r", -1, -2, std::string("A\0B", 3)}}}};
  check(Cut::seal(-2, single) ==
        "49c7366ab485288d5b463d797784818dc2de64b51720044219b38d0645b433e3");
  std::array sources{Source{"feed",
                            "A",
                            "cut1",
                            3,
                            true,
                            {{9, 1, 1, "a", 100, 98, "100.0000"},
                             {2, 2, 2, "b", 111, 101, "future"},
                             {4, 3, 3, "c", 111, 100, "100.00006"}}},
                     Source{"feed",
                            "B",
                            "cut1",
                            1,
                            true,
                            {{2, 1, 1, "d", 99, 80, std::string("B\0D", 3)}}}};
  const auto pin = Cut::seal(100, sources);
  const auto c = Cut::verify(100, sources, pin);
  const auto view = c.visible();
  check(view.size() == 2 && view[0].rows.size() == 2 &&
        view[0].rows.back().arrival == 3);
  check(view[0].rows[0].value == "100.0000" &&
        view[1].rows.front().value == std::string("B\0D", 3));
  rejects([&] { Cut::verify(99, sources, pin); });
  rejects([&] { Cut::verify(100, sources, ""); });
  rejects([&] { Cut::seal(100, {}); });
  auto bad = sources;
  bad[0].rows[0].receipt_root = "other";
  rejects([&] { Cut::verify(100, bad, pin); });
  bad = sources;
  bad[1].complete_prefix = false;
  rejects([&] { Cut::seal(100, bad); });
  bad = sources;
  bad[1].known_through = 0;
  rejects([&] { Cut::seal(100, bad); });
  bad = sources;
  bad[1] = bad[0];
  rejects([&] { Cut::seal(100, bad); });
  bad = sources;
  bad[0].rows[1].arrival = 3;
  rejects([&] { Cut::seal(100, bad); });
  bad = sources;
  bad[0].rows[1].request_id = 9;
  rejects([&] { Cut::seal(100, bad); });
  bad = sources;
  bad[0].rows[1].generation = 1;
  rejects([&] { Cut::seal(100, bad); });
  bad = sources;
  bad[1].rows[0].value.reset();
  const auto missing = Cut::seal(100, bad);
  bad[1].rows[0].value = "";
  check(missing != Cut::seal(100, bad));
  Decision d{"id",
             std::string(64, 'a'),
             std::string(64, 'b'),
             std::string(64, 'c'),
             {},
             "SELL"};
  const auto lineage = bind_decision(c, d);
  auto fork = d;
  fork.parent_sha256 = lineage;
  check(bind_decision(c, fork) != lineage &&
        first_divergence(c, d, c, fork)->kind == Difference::decision);
  check(!first_divergence(c, d, c, d));
  fork.parent_sha256 = "truncated";
  rejects([&] { bind_decision(c, fork); });
  auto compare = [&](const auto &data) {
    auto delta =
        first_divergence(c, d, Cut::verify(100, data, Cut::seal(100, data)), d);
    check(delta.has_value());
    return *delta;
  };
  bad = sources;
  bad[0].rows[1].value = "different hidden row";
  check(compare(bad).kind == Difference::hidden_prefix);
  bad = sources;
  bad[1].snapshot = "new";
  check(compare(bad).kind == Difference::snapshot);
  bad = sources;
  bad[0].rows[0].value = "100";
  check(compare(bad).kind == Difference::row && compare(bad).arrival == 1);
  auto longer = sources;
  longer[0].rows[2].exchange_ns = 102;
  auto shorter = sources;
  shorter[0].known_through = 2;
  shorter[0].rows.pop_back();
  auto verify = [](const auto &inputs) {
    return Cut::verify(100, inputs, Cut::seal(100, inputs));
  };
  const auto extended = first_divergence(c, d, verify(shorter), d);
  check(extended && extended->kind == Difference::frontier &&
        extended->arrival == 3);
  shorter[0].rows[1].exchange_ns = 100;
  const auto left = verify(longer), right = verify(shorter);
  for (const auto &delta : {first_divergence(left, d, right, d),
                            first_divergence(right, d, left, d)})
    check(delta && delta->kind == Difference::row && delta->source_index == 0 &&
          delta->arrival == 2);
  std::swap(sources[0], sources[1]);
  rejects([&] { Cut::verify(100, sources, pin); });
  check(compare(sources).kind == Difference::source);
  check(c.digest() == pin && bind_decision(c, d) == lineage);
}
