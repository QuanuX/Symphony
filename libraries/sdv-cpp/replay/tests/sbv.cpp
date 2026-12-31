// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
#include "check.hpp"
#include <array>
#include <sdv/replay/sbv.hpp>
#ifdef SDV_REPLAY_RECORD_STORE
#include <sdv/hivedb.hpp>
#include <sdv/replay/sdk.hpp>
#endif
using namespace sdv::replay;

namespace {
std::string mbo(std::uint64_t exchange, std::uint64_t price,
                std::uint64_t sequence) {
  std::string bytes(64, 0);
  auto put = [&](std::size_t at, std::uint64_t v, unsigned width) {
    for (unsigned i = 0; i < width; ++i) {
      bytes.at(at + i) = static_cast<char>(v & 255U);
      v >>= 8;
    }
  };
  put(0, 16, 1);
  put(1, 160, 1);
  put(2, 3, 2);
  put(4, 101, 4);
  put(8, exchange, 8);
  put(16, 22, 8);
  put(24, price, 8);
  put(32, 9, 4);
  put(36, 128, 1);
  put(37, 5, 1);
  put(38, 'A', 1);
  put(39, 'B', 1);
  put(40, exchange + 1, 8);
  put(48, 0xfffffffdU, 4);
  put(52, sequence, 4);
  put(56, exchange + 2, 8);
  return bytes;
}
struct Output {
  sbv_owned_bytes_v1 value{
      sizeof(sbv_owned_bytes_v1), 1, nullptr, 0, nullptr, nullptr};
  ~Output() {
    if (value.release)
      value.release(value.owner, value.data, value.size);
  }
  std::string text() const {
    check(value.release && value.data && value.size <= 4096);
    return {reinterpret_cast<const char *>(value.data),
            static_cast<std::size_t>(value.size)};
  }
};
std::uint32_t running(void *) { return SBV_CALL_RUNNING; }
} // namespace
int main() {
  std::array inputs{
      Source{"dbn",
             "example",
             "authorized",
             2,
             true,
             {{8, 1, 1, "first", 92, 82, mbo(82, 100000123000, 51)},
              {6, 2, 2, "second", 97, 80, mbo(80, 100000122999, 52)}}}};
#ifdef SDV_REPLAY_RECORD_STORE
  namespace v = sdv::v1;
  const auto dir = std::filesystem::current_path() / "mbo";
  hivedb::create_records(dir, 31, 2, 88);
  const auto allow = [](const v::Access &a) {
    return a.operation == v::Operation::read ||
           a.operation == v::Operation::append;
  };
  std::string head;
  {
    v::HiveDBRecords store("mbo", dir, 31, 2, 88);
    v::Session writer(store, "capture", allow);
    for (const auto &item : inputs[0].rows)
      head = writer
                 .append({item.request_id,
                          head,
                          {item.ingress_ns, item.exchange_ns, item.value}})
                 .root;
  }
  v::HiveDBRecords reopened("mbo", dir, 31, 2, 88);
  v::Session reader(reopened, "study", [](const v::Access &a) {
    return a.operation == v::Operation::read;
  });
  auto retained = read_prefix(reader, head, std::array<v::Id, 2>{8, 6}, true);
  for (std::size_t i = 0; i < 2; ++i)
    check(retained.rows[i].value == inputs[0].rows[i].value);
  check(retained.rows[1].receipt_root == head);
  inputs[0] = std::move(retained);
#endif
  const auto seal = Cut::seal(85, inputs);
  const auto cut = Cut::verify(85, inputs, seal);
  sbv_provider_api_v1 api{};
  api.struct_size = sizeof(api);
  api.abi_version = 1;
  check(symphony_sbv_provider_api_v1(&api) == SBV_PROVIDER_OK);
  const sbv_call_context_v1 ctx{
      sizeof(sbv_call_context_v1), 1, 0, 0, nullptr, running};
  const std::uint8_t config[]{'{', '}'};
  const sbv_bytes_v1 cfg{sizeof(sbv_bytes_v1), 1, config, 2};
  void *instance = nullptr;
  {
    Output error;
    check(api.strategy_create(&ctx, &cfg, &instance, &error.value) ==
              SBV_PROVIDER_OK &&
          instance);
  }
  unsigned calls = 0;
  visit_mbo(cut, 0, [&](const sbv_strategy_event_v1 &input) {
    check(input.event->source_ordinal == calls &&
          input.event->ts_in_delta == -3 && input.event->has_ts_out);
    check(input.event->ts_recv == input.event->ts_event + 1);
    Output out, error;
    check(api.strategy_event(instance, &ctx, &input, &out.value,
                             &error.value) == SBV_PROVIDER_OK);
    check(out.text().find(calls == 0 ? "100000123000" : "100000122999") !=
          std::string::npos);
    ++calls;
  });
  {
    Output out, error;
    check(api.strategy_finish(instance, &ctx, &out.value, &error.value) ==
          SBV_PROVIDER_OK);
    check(out.text().find("\"events\":\"2\"") != std::string::npos);
  }
  api.strategy_destroy(instance);
  check(calls == 2);
  // Even a malformed final event rejects the complete batch before any
  // delivery.
  const auto fail = [&](std::int64_t at) {
    const auto other = Cut::verify(at, inputs, Cut::seal(at, inputs));
    rejects([&] { visit_mbo(other, 0, [&](const auto &) { ++calls; }); });
    check(calls == 2);
  };
  fail(81);
  inputs[0].rows[1].exchange_ns = 83;
  fail(85);
  inputs[0].rows[1].value = "100.000123000000";
  fail(85);
}
