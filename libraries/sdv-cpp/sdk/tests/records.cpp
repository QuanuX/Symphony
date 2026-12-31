// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <sdv/conformance.hpp>
#include <sdv/hivedb.hpp>
#include <filesystem>
#include <iostream>

int main() {
  using namespace sdv::v1;
  using namespace sdv::v1::conformance;
  const auto path = std::filesystem::current_path() / "scratch";
  hivedb::create_records(path, 31, 2, 88);
  HiveDBRecords store("feed", path, 31, 2, 88);
  check(store.describe().persistence == Persistence::local_commit);
  const auto head = exercise_scratch(store);
  const auto allow = [](const Access &) { return true; };
  const Request original{11, "", {100, 80, std::string("+001.00500")}};
  // Simulate a process reopening with the original intent retained by its host.
  HiveDBRecords reopened("feed", path, 31, 2, 88, original);
  Session recovery(reopened, "operator", allow);
  expect(Code::unresolved, [&] { (void)recovery.append(original); });
  const auto recovered = recovery.recover(original);
  check(recovered && recovered->arrival == 1);
  check(recovery.append(original) == recovered);
  check(recovery.read(11, head.root) == Observation{*recovered, original.payload});
  check(hivedb::RecordSnapshot(path).size() == 4);
  HiveDBRecords foreign("feed", path, 31, 3, 88);
  Session wrong(foreign, "operator", allow);
  expect(Code::stale, [&] { (void)wrong.read(11, head.root); });
  expect(Code::stale, [&] { (void)wrong.append({100, head.root, original.payload}); });
  check(hivedb::RecordSnapshot(path).size() == 4);
  std::cout << "SDV v1 HiveDB record round trip, restart and lost-response checks passed\n";
}
