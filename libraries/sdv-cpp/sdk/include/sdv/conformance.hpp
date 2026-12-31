// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <sdv/provider.hpp>

namespace sdv::v1::conformance {
inline void check(bool value) {
  if (!value)
    throw std::runtime_error("SDV conformance invariant failed");
}
template <class F> inline void expect(Code code, F operation) {
  try {
    operation();
  } catch (const Error &error) {
    if (error.code() == code)
      return;
    throw;
  }
  throw std::runtime_error("SDV negative case accepted");
}

// Validate a read-only or read/write implementation on a known fixture.
// Disclosure to the test principal must have been authorized by the host.
inline void verify_read(Provider &provider, const Observation &expected, std::string_view head) {
  const auto d = provider.describe();
  Session reader(provider, "fixture-reader", [&](const Access &a) {
    return a.descriptor == d && a.principal == "fixture-reader" && a.operation == Operation::read &&
           a.request_id == expected.receipt.request_id && a.expected_head == head;
  });
  check(reader.read(expected.receipt.request_id, head) == expected);
  expect(Code::denied, [&] { (void)reader.read(0, head); });
  const auto append_error = d.supports(Operation::append) ? Code::denied : Code::unsupported;
  expect(append_error, [&] { (void)reader.append({17, {}, expected.payload}); });
}

// Mutating test for a NEW, EMPTY, DISPOSABLE instance only. Never run against
// a production binding. Exercises exact one-record requests in the v1 profile.
inline Receipt exercise_scratch(Provider &provider) {
  const auto d = provider.describe();
  check(d.operations == all_operations && d.byte_limit >= 12);
  Session session(provider, "fixture-owner", [&](const Access &a) {
    return a.descriptor == d && a.principal == "fixture-owner";
  });
  const Request first{11, "", {100, 80, std::string("+001.00500")}};
  check(!session.reconcile(first));
  const auto a = session.append(first);
  check(a.arrival == 1 && a.generation == 1 && a.request_id == 11);
  verify_read(provider, {a, first.payload}, a.root);
  check(!session.read(99, a.root));
  expect(Code::invalid, [&] { (void)session.read(0, a.root); });
  expect(Code::invalid, [&] { (void)session.read(11, ""); });
  expect(Code::invalid, [&] { (void)session.append({0, a.root, {1, 2, {}}}); });
  expect(Code::limit,
         [&] { (void)session.append({77, a.root, {3, 4, std::string(d.byte_limit + 1, 'x')}}); });
  expect(Code::stale, [&] { (void)session.append({12, "", first.payload}); });
  expect(Code::conflict, [&] { (void)session.append({11, a.root, first.payload}); });
  auto changed = first;
  changed.payload.value = "1.005";
  expect(Code::conflict, [&] { (void)session.append(changed); });
  expect(Code::conflict, [&] { (void)session.reconcile(changed); });
  changed = first;
  ++changed.payload.exchange_ns;
  expect(Code::conflict, [&] { (void)session.reconcile(changed); });

  const Request late{23, a.root, {110, 70, std::string("x\0y", 3)}};
  // Deliberately drop the acknowledgement. Resolve by the entire request.
  (void)session.append(late);
  const auto b = session.reconcile(late);
  check(b && b->arrival == 2 && b->generation == 2);
  expect(Code::stale, [&] { (void)session.read(11, a.root); });
  check(session.append(first) == a);
  check(session.reconcile(first) == a);
  check(session.append(late) == b);
  const auto c = session.append({41, b->root, {111, 71, std::nullopt}});
  const auto e = session.append({90, c.root, {112, 72, std::string{}}});
  check(c.arrival == 3 && e.arrival == 4 && e.generation == 4);
  verify_read(provider, {a, first.payload}, e.root);
  verify_read(provider, {*b, late.payload}, e.root);
  verify_read(provider, {c, {111, 71, std::nullopt}}, e.root);
  verify_read(provider, {e, {112, 72, std::string{}}}, e.root);
  return e;
}
} // namespace sdv::v1::conformance
