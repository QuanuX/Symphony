// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <sdv/conformance.hpp>
#include <sdv/hivedb.hpp>
#include <filesystem>
#include <iostream>

namespace {
namespace fs = std::filesystem;
using namespace sdv::v1;
using namespace sdv::v1::conformance;

void read_pair() {
  using Route = HiveDBReadPair::Route;
  const auto base = fs::current_path();
  const auto primary = base / "primary", standby = base / "standby", offline = base / "offline";
  const auto allow = [](const Access &) { return true; };
  const Request first{81, "", {100, 80, std::string("+00100.00012300")}};
  const auto seed = [&](const fs::path &dir, std::string second) {
    hivedb::create_records(dir, 31, 2, 88);
    HiveDBRecords writer("feed", dir, 31, 2, 88);
    Session session(writer, "operator", allow);
    const auto a = session.append(first);
    const auto b = session.append({82, a.root, {101, 75, std::move(second)}});
    return std::pair{a, b};
  };
  const auto [start, head] = seed(primary, std::string("b\0y", 3));
  const auto replica = seed(standby, std::string("b\0y", 3));
  check(replica.first == start && replica.second == head);
  const Observation expected{start, first.payload};
  expect(Code::invalid, [&] {
    HiveDBReadPair duplicate("feed", primary, primary, 31, 2, 88, head, "research", allow, allow);
  });
  expect(Code::denied, [&] {
    HiveDBReadPair no_grant("feed", primary, standby, 31, 2, 88, head, "research", allow, {});
  });
  unsigned primary_calls = 0, standby_calls = 0;
  bool grant = true, permit_standby = true;
  const auto principal_policy = [&](const Access &a) {
    ++primary_calls;
    return grant && a.operation == Operation::read && a.principal == "research" &&
           a.descriptor.operations == read_only && a.descriptor.dataset == "feed";
  };
  const auto replica_policy = [&](const Access &a) {
    ++standby_calls;
    return permit_standby && a.principal == "research" && a.operation == Operation::read &&
           a.expected_head == head.root && a.request_id == 81;
  };
  HiveDBReadPair pair("feed", primary, standby, 31, 2, 88, head, "research", principal_policy,
                      replica_policy);
  const auto &reader = pair.session();
  check(reader.read(81, head.root) == expected && pair.route() == Route::primary);
  check(!reader.read(99, head.root));
  expect(Code::unsupported, [&] { (void)reader.reconcile(first); });
  expect(Code::stale, [&] { (void)reader.read(81, start.root); });
  check(standby_calls == 0);
  fs::rename(primary, offline);
  grant = false;
  expect(Code::denied, [&] { (void)reader.read(81, head.root); });
  check(primary_calls == 4 && standby_calls == 0);
  grant = true;
  check(reader.read(81, head.root) == expected && pair.route() == Route::standby);
  check(standby_calls == 1);
  HiveDBReadPair binary("feed", primary, standby, 31, 2, 88, head, "research", allow, allow);
  const auto row = binary.session().read(82, head.root);
  check(row && row->receipt == head && row->payload.value == std::string("b\0y", 3));
  check(binary.route() == Route::standby);
  fs::rename(offline, primary);
  check(reader.read(81, head.root) == expected && pair.route() == Route::standby);
  grant = false;
  expect(Code::denied, [&] { (void)reader.read(81, head.root); });
  check(standby_calls == 2);
  grant = true;
  permit_standby = false;
  expect(Code::denied, [&] { (void)reader.read(81, head.root); });
  check(standby_calls == 3 && pair.route() == Route::failed);
  expect(Code::unavailable, [&] { (void)reader.read(81, head.root); });

  // A stale primary, malformed publication or partial directory cannot route
  // around the failure even if an intact second copy exists.
  const auto stale = base / "older";
  hivedb::create_records(stale, 31, 2, 88);
  HiveDBRecords lagging("feed", stale, 31, 2, 88);
  check(Session(lagging, "operator", allow).append(first) == start);
  const auto divergent = base / "different";
  check(seed(divergent, "changed").second != head);
  const auto partial = base / "partial";
  fs::create_directory(partial);
  const auto tailed = base / "tailed";
  fs::copy(primary, tailed, fs::copy_options::recursive);
  std::ofstream(tailed / "manifest.hive", std::ios::app | std::ios::binary).put('x');
  const auto reject = [&](const fs::path &first_path, const fs::path &other, Code code) {
    HiveDBReadPair candidate("feed", first_path, other, 31, 2, 88, head, "research", allow, allow);
    expect(code, [&] { (void)candidate.session().read(81, head.root); });
    check(candidate.route() == Route::failed);
  };
  reject(stale, standby, Code::stale);
  reject(divergent, standby, Code::stale);
  reject(partial, standby, Code::unavailable);
  reject(tailed, standby, Code::invalid);
  reject(offline, stale, Code::stale);
  reject(offline, divergent, Code::stale);
  reject(offline, partial, Code::unavailable);
  reject(offline, tailed, Code::invalid);
  HiveDBReadPair foreign("feed", offline, standby, 31, 3, 88, head, "research", allow, allow);
  expect(Code::stale, [&] { (void)foreign.session().read(81, head.root); });
  auto forged = head;
  forged.request_id = first.request_id;
  HiveDBReadPair wrong("feed", offline, standby, 31, 2, 88, forged, "research", allow, allow);
  expect(Code::stale, [&] { (void)wrong.session().read(81, head.root); });

  // Remove a non-requested object. A read of a different row and a miss
  // must both wait for a complete, verified prefix on the selected standby.
  const auto incomplete = base / "incomplete";
  fs::copy(standby, incomplete, fs::copy_options::recursive);
  unsigned removed = 0;
  for (const auto &file : fs::directory_iterator(stale)) {
    if (file.path().extension() == ".hvr")
      removed += fs::remove(incomplete / file.path().filename());
  }
  check(removed == 1);
  for (Id id : {82, 99}) {
    HiveDBReadPair missing("feed", offline, incomplete, 31, 2, 88, head, "research", allow, allow);
    expect(Code::unavailable, [&] { (void)missing.session().read(id, head.root); });
    check(missing.route() == Route::failed);
  }
  check(hivedb::RecordSnapshot(primary).size() == 2 && hivedb::RecordSnapshot(standby).size() == 2);
  std::cout << "SDV pinned read failover, authorization and divergence checks passed\n";
}
} // namespace

int main() {
  read_pair();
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
