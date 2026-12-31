// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
// Offline end-to-end probe. Pass absolute paths to four trusted local artifacts.
// node snapshot.mjs /path/to/qxctl /path/to/sdv-hivedb /path/to/reader.sha256 /path/to/hive
import assert from 'node:assert/strict';
import { execFileSync, spawn, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { closeSync, constants, mkdirSync, mkdtempSync, openSync, readFileSync,
  rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { isAbsolute, join } from 'node:path';
import { createInterface } from 'node:readline';

const paths = process.argv.slice(2);
assert(paths.length === 4 && paths.every(isAbsolute),
  'usage: node snapshot.mjs /abs/qxctl /abs/sdv-hivedb /abs/reader.sha256 /abs/hive');
const [cli, provider, fingerprint, writer] = paths;
const sha = data => createHash('sha256').update(data).digest('hex');
const readerPin = readFileSync(fingerprint, 'ascii').trim();
assert.match(readerPin, /^[0-9a-f]{64}$/);
// Pins computed here apply to this local smoke test only. Deployment hosts
// must authenticate their artifacts and manifests from independent sources.
const binaryPin = sha(readFileSync(provider));
const zero = '0'.repeat(64);
const rows = [
  ['1', '1000', '100', '12'], ['2', '1000', '90', '24'], ['3', '999', '100', '24'],
  ['4', '1005', '80', '-5'], ['5', '1007', '130', '12']
].map(([arrival_seq, ingress_ns, exchange_ns, value]) =>
  ({ arrival_seq, ingress_ns, exchange_ns, value }));
const dir = mkdtempSync(join(tmpdir(), 'sdv-snapshot-'));
const store = join(dir, 'closed');
let storeFd;
let singleReads = 0, warmReads = 0, rejections = 0;

function hive(...args) {
  const result = execFileSync(writer, args, { cwd: dir, encoding: 'utf8', timeout: 15000 });
  return Object.fromEntries(result.trim().split(/\s+/).slice(1).map(pair => pair.split('=')));
}

function append(file, start, end, parent, request) {
  const csv = rows.slice(start, end).map(row => Object.values(row).join(',') + '\n').join('');
  writeFileSync(join(dir, 'ticks.csv'), csv, { mode: 0o600 });
  return hive('append', file, '42', parent, request, 'ticks.csv').root;
}

function freeze(file, reference, generation, count, root) {
  const v = hive('verify', file);
  assert.equal(v.degraded, 'false');
  assert.equal(v.root, root);
  assert.equal(v.rows, count);
  assert.equal(v.generation, generation);
  const bytes = readFileSync(join(dir, file));
  const image = join(store, reference + '.hive');
  writeFileSync(image, bytes, { mode: 0o400, flag: 'wx' });
  const fields = { protocol: 'sdv.hivedb.snapshot/1', reference, role: 'hivedb.d02.ticks',
    stream: '7', epoch: '1', file_id: '42', generation, bytes: String(bytes.length), rows: count,
    image_sha256: sha(bytes), root_blake3: root, logical_blake3: v.logical };
  const data = Object.entries(fields).map(([k, value]) => k + '=' + value + '\n').join('');
  const pin = sha(data);
  const header = { ...fields, verified: true, provider: 'sdv-hivedb', provider_version: '0.2.0',
    reader_version: '0.1.0', reader_sha256: readerPin, manifest_sha256: pin,
    first_arrival: '1', last_arrival: count };
  return { image, data, pin, reference, header };
}

function args(leaf, capture, overrides = {}) {
  const flags = { provider, 'provider-sha256': binaryPin, 'reader-sha256': readerPin,
    'store-fd': '3', reference: capture.reference, 'manifest-sha256': capture.pin, ...overrides };
  return ['sdv', 'hive', leaf, '--json', ...Object.entries(flags).flatMap(([k,v]) => ['--' + k, v])];
}

function refusal(response, reason) {
  assert.equal(response.protocol, 'symphony.qxctl.error.v1');
  assert.equal(response.outcome, 'error');
  assert.equal(response.exit_code, 1);
  assert.equal(response.error.engine_code || response.error.code, reason);
  assert(!('row' in response || 'items' in response || 'receipt' in response));
  ++rejections;
}

function once(capture, leaf, flags, expected) {
  const r = spawnSync(cli, args(leaf, capture, flags), { cwd: dir, encoding: 'utf8',
    input: capture.data, stdio: ['pipe', 'pipe', 'pipe', storeFd], timeout: 15000, maxBuffer: 65536 });
  if (r.error) throw r.error;
  assert.equal(r.stderr, '');
  const response = JSON.parse(r.stdout);
  if (typeof expected === 'string') {
    assert.equal(r.status, 1);
    refusal(response, expected);
  } else {
    assert.equal(r.status, 0);
    assert.deepEqual(response, { ...capture.header, operation: 'snapshot.' + leaf, ...expected });
    ++singleReads;
  }
}

const grant = capture => 'advance ' + capture.reference + ' ' + capture.pin + ' ' +
  Buffer.byteLength(capture.data) + '\n' + capture.data;

// Keep one qxctl process and one provider open across all lookups and barriers.
// FD 3 carries the directory, FD 4 the initial manifest and FD 5 the grants.
// The client request stream can request an advance but cannot supply its target.
async function warm(leaf, initial, grants, exercise, expectedExit = 0) {
  const fds = ['pipe', 'pipe', 'pipe', storeFd];
  const flags = { 'manifest-fd': '4' };
  const addInput = (name, body) => {
    const file = join(dir, name);
    writeFileSync(file, body, { mode: 0o600 });
    fds.push(openSync(file, 'r'));
  };
  let child, closed;
  try {
    addInput('initial', initial.data);
    if (leaf === 'follow') {
      flags['updates-fd'] = '5';
      addInput('grants', grants);
    }
    child = spawn(cli, args(leaf, initial, flags), { cwd: dir, stdio: fds, timeout: 20000 });
    let diagnostic = '';
    child.stderr.setEncoding('utf8');
    child.stderr.on('data', chunk => { diagnostic += chunk; });
    const inputErrors = [];
    child.stdin.on('error', err => inputErrors.push(err));
    closed = new Promise(resolve => child.once('close', (status, signal) => resolve({ status, signal })));
    const replies = createInterface({ input: child.stdout, crlfDelay: Infinity })[Symbol.asyncIterator]();
    const exchange = async frame => {
      if (frame) child.stdin.write(frame);
      const reply = await replies.next();
      assert(!reply.done, 'unexpected end of ' + leaf + ' stream: ' + diagnostic);
      return JSON.parse(reply.value);
    };
    const lookup = async (capture, exchange_ns, known_through, row, age = '-') => {
      const response = await exchange(exchange_ns + ' ' + known_through + ' ' + age + '\n');
      assert.deepEqual(response, { ...capture.header, operation: 'snapshot.as-of',
        exchange_ns, known_through, row, ...(age === '-' ? {} : { max_age_ns: age }) });
      ++warmReads;
    };
    assert.deepEqual(await exchange(), { ...initial.header, operation: 'snapshot.' + leaf });
    await exercise(lookup, exchange);
    child.stdin.end();
    assert((await replies.next()).done, 'unexpected response after session or failed barrier');
    assert.deepEqual(await closed, { status: expectedExit, signal: null });
    assert.equal(diagnostic, '');
    assert.deepEqual(inputErrors, []);
  } finally {
    if (child && child.exitCode === null && child.signalCode === null) child.kill();
    if (closed) await closed;
    for (const fd of fds.slice(4)) closeSync(fd);
  }
}

try {
  mkdirSync(store, { mode: 0o700 });
  storeFd = openSync(store, constants.O_RDONLY | constants.O_DIRECTORY);
  hive('create', 'source', '7', '1', '42');
  const first = append('source', 0, 3, 'empty', '9');
  const before = freeze('source', 'before', '1', '3', first);
  const ticks = freeze('source', 'ticks', '2', '5', append('source', 3, 5, first, '10'));
  assert.equal(first, '8d63d2e5b994752811ebd4a19f7cef5d0de357bdbe1d881a2450824de63f0b96');
  assert.equal(ticks.pin, '82f68a7f57f44d71476885cb3bce6049676b04d5d48ea8e6a56066e9ba9152b4');

  // A second valid history has the same ticks but a different first receipt.
  hive('create', 'branch', '7', '1', '42');
  const other = append('branch', 0, 3, 'empty', '11');
  const fork = freeze('branch', 'fork', '2', '5', append('branch', 3, 5, other, '10'));
  assert.equal(fork.header.logical_blake3, ticks.header.logical_blake3);
  assert.notEqual(other, first);

  once(ticks, 'inspect', {}, {});
  once(ticks, 'verify', {}, {});
  once(fork, 'verify', {}, {});
  once(ticks, 'receipt', { 'request-id': '9' }, { request_id: '9',
    receipt: { request_id: '9', generation: '1', first_seq: '1', last_seq: '3', root_blake3: first } });
  once(ticks, 'as-of', { 'exchange-ns': '85', 'known-through': '3' },
    { exchange_ns: '85', known_through: '3', row: null });
  once(ticks, 'scan', { after: '1', 'known-through': '5', first: '2' },
    { after: '1', known_through: '5', first: '2', items: rows.slice(1, 3), has_more: true });
  once(ticks, 'verify', { 'provider-sha256': zero }, 'provider_mismatch');
  once(ticks, 'verify', { 'reader-sha256': zero }, 'reader_mismatch');
  once(ticks, 'verify', { 'manifest-sha256': zero }, 'manifest_mismatch');

  await warm('session', ticks, '', async lookup => {
    for (let i = 0; i < 8; ++i) {
      await lookup(ticks, '100', '2', rows[0], '0');
      await lookup(ticks, '100', '3', rows[2]);
      await lookup(ticks, '85', '3', null);
      await lookup(ticks, '85', '4', rows[3], '5');
    }
  });
  await warm('follow', before, grant(ticks), async (lookup, exchange) => {
    await lookup(before, '85', '3', null);
    assert.deepEqual(await exchange('advance\n'), { ...ticks.header, operation: 'snapshot.advance' });
    for (let i = 0; i < 8; ++i) {
      await lookup(ticks, '85', '3', null);
      await lookup(ticks, '85', '4', rows[3]);
      await lookup(ticks, '130', '5', rows[4]);
    }
  });
  for (const [wire, reason] of [[grant(fork), 'lineage_mismatch'],
    [grant(ticks).replace(ticks.pin, zero), 'manifest_mismatch']]) {
    await warm('follow', before, wire, async (_, exchange) => {
      refusal(await exchange('advance\n85 3 -\n'), reason);
    }, 1);
  }
  for (const snapshot of [before, ticks, fork])
    assert.equal(sha(readFileSync(snapshot.image)), snapshot.header.image_sha256);
  console.log(JSON.stringify({ commands: 7, singleReads, warmReads, advances: 1, rejections,
    manifestSha256: ticks.pin, readerSha256: readerPin, providerSha256: binaryPin }));
} finally {
  if (storeFd !== undefined) closeSync(storeFd);
  rmSync(dir, { recursive: true, force: true });
}
