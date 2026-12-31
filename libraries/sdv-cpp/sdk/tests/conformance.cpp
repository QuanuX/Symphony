// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include <sdv/conformance.hpp>
#include <sdv/reference.hpp>
#include <iostream>

namespace {
using namespace sdv::v1;
using namespace sdv::v1::conformance;
const Request first{7, "", {10, 8, std::string("0.00001")}};
const Receipt receipt{7, 1, 1, "example-1"};
bool allow(const Access &) { return true; }

struct Fixture final : Provider {
  Descriptor current{"fixture", "feed"};
  std::optional<Observation> result{Observation{receipt, first.payload}};
  bool committed = false;
  unsigned attempts = 0;
  unsigned lookups = 0;
  Descriptor describe() const override { return current; }

private:
  std::optional<Observation> fetch(Id, std::string_view) override { return result; }
  Receipt commit(const Request &) override {
    ++attempts;
    throw std::runtime_error("lost response");
  }
  std::optional<Receipt> lookup(const Request &request) override {
    ++lookups;
    if (request != first)
      throw Error(Code::conflict, "changed request");
    if (committed)
      return receipt;
    return std::nullopt;
  }
};

void admission() {
  Fixture provider;
  verify_read(provider, *provider.result, receipt.root);
  expect(Code::denied, [&] { Session denied(provider, "", allow); });
  expect(Code::denied, [&] { Session denied(provider, "user", {}); });
  Session reader(provider, "user", allow);
  provider.result->receipt.request_id = 8;
  expect(Code::corrupt, [&] { (void)reader.read(7, receipt.root); });
  provider.result->receipt = receipt;
  provider.result->payload.value = std::string(max_value_bytes + 1, '0');
  expect(Code::corrupt, [&] { (void)reader.read(7, receipt.root); });
  provider.current.dataset = "other";
  expect(Code::stale, [&] { (void)reader.read(7, receipt.root); });
  provider.current.version++;
  expect(Code::unsupported, [&] { Session invalid(provider, "user", allow); });
  provider.current.version = protocol_version;
  provider.current.operations = 256;
  expect(Code::unsupported, [&] { Session invalid(provider, "user", allow); });
  provider.current.operations = read_only | flag(Operation::append);
  expect(Code::invalid, [&] { Session invalid(provider, "user", allow); });
}

void lost_response(bool committed) {
  Fixture provider;
  provider.current.operations = all_operations;
  provider.committed = committed;
  bool revoked = false;
  Session writer(provider, "writer",
                 [&](const Access &a) { return !revoked && a.operation != Operation::recover; });
  Session recovery(provider, "recovery", [](const Access &a) {
    return a.operation == Operation::recover || a.operation == Operation::reconcile;
  });
  Session other(provider, "other", allow);
  Session recover_only(provider, "recover-only",
                       [](const Access &a) { return a.operation == Operation::recover; });
  expect(Code::denied, [&] { (void)recover_only.recover(first); });
  expect(Code::outcome_unknown, [&] { (void)writer.append(first); });
  expect(Code::denied, [&] { (void)recover_only.recover(first); });
  expect(Code::denied, [&] { (void)recover_only.recover({7, "", {10, 8, {}}}); });
  check(provider.lookups == 0);
  expect(Code::unresolved, [&] { (void)other.append(first); });
  check(writer.reconcile(first).has_value() == committed);
  expect(Code::denied, [&] { (void)writer.recover(first); });
  expect(Code::denied, [&] { (void)recovery.append(first); });
  revoked = true;
  expect(Code::denied, [&] { (void)writer.reconcile(first); });
  expect(Code::conflict, [&] { (void)recovery.recover({7, "", {10, 8, {}}}); });
  expect(Code::unresolved, [&] { (void)other.append(first); });
  const auto result = recovery.recover(first);
  check(result.has_value() == committed && (!result || *result == receipt));
  expect(Code::conflict, [&] { (void)recovery.recover(first); });
  check(provider.attempts == 1 && provider.lookups == 2);
}

void reference_identity() {
  Reference a("feed"), b("feed");
  Session left(a, "user", allow), right(b, "user", allow);
  const auto x = left.append(first);
  const auto y = right.append(first);
  check(x.root != y.root && x.generation == y.generation);
  expect(Code::stale, [&] { (void)right.read(first.request_id, x.root); });
  expect(Code::stale, [&] { (void)left.read(first.request_id, y.root); });

  constexpr auto max = std::numeric_limits<Id>::max();
  std::atomic<Id> last{max - 1};
  check(detail::allocate_instance(last) == max);
  expect(Code::limit, [&] { (void)detail::allocate_instance(last); });
  check(last.load() == max);
}
} // namespace

int main() {
  admission();
  reference_identity();
  lost_response(false);
  lost_response(true);
  Reference reference("test");
  (void)exercise_scratch(reference);
  std::cout << "SDV v1 reference, admission and lost-response checks passed\n";
}
