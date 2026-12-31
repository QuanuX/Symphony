// SPDX-License-Identifier: AGPL-3.0-only
// Test-only writer. The adapters never derive trusted expectations from user data.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { chmodSync, mkdirSync, readFileSync, unlinkSync, writeFileSync } from 'node:fs';
import { isAbsolute, join } from 'node:path';
import { sha } from './provider.js';

const [writer, dir] = process.argv.slice(2);
assert(isAbsolute(writer) && dir);
mkdirSync(dir, { mode: 0o700 });
const store = join(dir, 'store');
mkdirSync(store, { mode: 0o700 });
function run(...args) {
  const output = execFileSync(writer, args, { cwd: dir, encoding: 'utf8' });
  return Object.fromEntries(output.trim().split(' ').slice(1).map(kv => kv.split('=')));
}

// Synthetic 100 ns arrivals with recurring bursts of delayed messages. Exchange
// times are quantized to 500 ns, giving repeated timestamps and late arrivals.
const rows = [];
const epoch = 1735000000000000000n;
for (let seq = 1; seq <= 65536; seq++) {
  const ingress = seq * 100;
  const delay = 2000 + seq * 173 % 4300 + (seq % 131 < 7 ? 53000 : 0);
  const exchange = Math.floor((ingress - delay) / 500) * 500;
  rows.push({ arrival_seq: String(seq), ingress_ns: String(epoch + BigInt(ingress)),
    exchange_ns: String(epoch + BigInt(exchange)), value: String(11890000 + seq * 37 % 101) });
}
const image = 'store/ticks.hive';
run('create', image, '7', '1', '42');
let parent = 'empty';
for (let batch = 0; batch < 2; batch++) {
  const block = rows.slice(batch * 32768, (batch + 1) * 32768);
  writeFileSync(join(dir, 'batch.csv'), block.map(tick => Object.values(tick).join(',')).join('\n') + '\n');
  parent = run('append', image, '42', parent, String(batch + 9), 'batch.csv').root;
}
unlinkSync(join(dir, 'batch.csv'));
chmodSync(join(dir, image), 0o400);
const s = run('verify', image);
assert.equal(s.version, '2');
assert.equal(s.degraded, 'false');
assert.equal(s.rows, String(rows.length));
assert.equal(s.root, parent);
const bytes = readFileSync(join(dir, image));
const metadata = { protocol: 'sdv.hivedb.snapshot/1', reference: 'ticks', role: 'hivedb.d02.ticks',
  stream: s.stream, epoch: s.epoch, file_id: s.file_id, generation: s.generation, bytes: bytes.length,
  rows: s.rows, image_sha256: sha(bytes), root_blake3: s.root, logical_blake3: s.logical };
const manifest = Object.entries(metadata).map(([k, v]) => k + '=' + v + '\n').join('');
writeFileSync(join(dir, 'ticks.manifest'), manifest, { mode: 0o400 });

// Independent oracle, evaluated from the generated source rows only. Resolve
// exchange-time ties by last arrival visible at this query's knowledge frontier.
const expected = [], scans = [];
for (let i = 0; i < 100; i++) {
  const through = i === 0 ? 32768 : 1024 + (i * 8537 % 64513);
  const at = BigInt(rows[through - 1].ingress_ns) - BigInt((i * 3547) % 72000);
  const age = i % 4 === 0 ? 100n : i % 4 === 1 ? 3000n : undefined;
  let best = null;
  for (let j = 0; j < through; j++) {
    const t = BigInt(rows[j].exchange_ns);
    if (t <= at && (best === null || t >= BigInt(best.exchange_ns))) best = rows[j];
  }
  if (best && age !== undefined && at - BigInt(best.exchange_ns) > age) best = null;
  expected.push({ exchange_ns: String(at), known_through: String(through),
    ...(age === undefined ? {} : { max_age_ns: String(age) }), row: best });
  const after = i === 0 ? 32704 : (i * 5333 % (rows.length - 128 + 1));
  const bound = i % 8 === 1 ? after + 128 : rows.length;
  scans.push({ after: String(after), known_through: String(bound), first: '128',
    items: rows.slice(after, after + 128), has_more: after + 128 < bound });
}
assert(expected.some(x => x.row === null) && expected.some(x => x.row !== null));
for (const [name, data] of [['expected', expected], ['scan', scans]])
  writeFileSync(join(dir, name + '.json'), JSON.stringify(data) + '\n', { mode: 0o400 });
console.log(JSON.stringify({ rows: rows.length, bytes: bytes.length, manifest_sha256: sha(manifest) }));
