// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include "check.hpp"
#include <array>
#include <sdv/reference.hpp>
#include <sdv/replay/sdk.hpp>
namespace v = sdv::v1;
using namespace sdv::replay;
int main() {
  v::Reference quotes("quotes"), risk("risk");
  auto allow = [](const v::Access &a) {
    return a.operation == v::Operation::read ||
           a.operation == v::Operation::append;
  };
  v::Session a(quotes, "research", allow), b(risk, "research", allow);
  const auto first = a.append({111, "", {80, 78, "0.0000000123400"}});
  const auto last = a.append({78, first.root, {115, 77, "0.0000000233400"}});
  const auto status = b.append({12, "", {82, 81, "OPEN"}});
  std::array<v::Id, 1> aid{111}, bid{12}, absent{999};
  std::array pinned{read_prefix(a, last.root, aid, true),
                    read_prefix(b, status.root, bid, true)};
  const auto p = Cut::seal(90, pinned);
  const auto cut = Cut::verify(90, pinned, p);
  check(cut.visible().size() == 2 &&
        cut.visible()[0].rows[0].value == "0.0000000123400");
  check(cut.visible()[0].rows[0].receipt_root == first.root);
  rejects([&] { read_prefix(a, last.root, absent, true); });
  rejects([&] { read_prefix(a, last.root, aid, false); });
  rejects(
      [&] { read_prefix(a, last.root, std::array<v::Id, 2>{78, 111}, true); });
  rejects<v::Error>([&] { read_prefix(a, first.root, aid, true); });
  v::Session blocked(quotes, "denied", [](const v::Access &) { return false; });
  rejects<v::Error>([&] { read_prefix(blocked, last.root, aid, true); });
}
