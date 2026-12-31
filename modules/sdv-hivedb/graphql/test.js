// SPDX-License-Identifier: AGPL-3.0-only
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { chmodSync, closeSync, constants, mkdtempSync, openSync, readFileSync,
  rmSync, symlinkSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { isAbsolute, join } from 'node:path';
import { createQueryService, documents } from './index.js';
import { sha } from './provider.js';

const [provider, readerSha256, writer] = process.argv.slice(2);
assert(isAbsolute(provider) && isAbsolute(writer));
const manifest = readFileSync(new URL('../providers/snapshot/examples/ticks.manifest',
  import.meta.url));
const manifestSha256 = '82f68a7f57f44d71476885cb3bce6049676b04d5d48ea8e6a56066e9ba9152b4';
const firstRoot = '8d63d2e5b994752811ebd4a19f7cef5d0de357bdbe1d881a2450824de63f0b96';
const snapshot = {
  stream: '7', epoch: '1', fileId: '42', generation: '2', rows: '5',
  firstArrival: '1', lastArrival: '5', bytes: '147456',
  imageSha256: '986db9bd28450d9c867bb8a868fa07a2cacd467d5e7feb718d815e8f62db6e6c',
  rootBlake3: 'ac518b1a9e19de20fb3f4d0c957bb53068b677c4eec594c0f17fcfb14b5c60ca',
  logicalBlake3: '08762e4c3592dc75db5114d5d5342398b4c5f26b3b1f88be9b756404dc17356f'
};
const csv = ['1,1000,100,12\n2,1000,90,24\n3,999,100,24\n', '4,1005,80,-5\n5,1007,130,12\n'];
const rows = csv.join('').trim().split('\n').map(s => {
  const [arrivalSeq, ingressNs, exchangeNs, value] = s.split(',');
  return { arrivalSeq, ingressNs, exchangeNs, value };
});
const receipt = { requestId: '9', generation: '1', firstSeq: '1', lastSeq: '3', rootBlake3: firstRoot };
const asOf = { exchangeNs: '100', knownThrough: '5' };
const scan = { after: '0', knownThrough: '5', first: 3 };
const cases = [
  ['inspect', {}, snapshot],
  ['verify', {}, snapshot],
  ['receipt', { requestId: '9' }, receipt],
  ['asOf', asOf, rows[2]],
  ['scan', scan, { items: rows.slice(0, 3), hasMore: true }]
];

const dir = mkdtempSync(join(tmpdir(), 'hive-graphql-'));
const storeFd = openSync(dir, constants.O_RDONLY | constants.O_DIRECTORY);
const image = join(dir, 'ticks.hive');
const actor = {};
let active = true;
const config = { provider, providerSha256: sha(readFileSync(provider)), readerSha256, storeFd,
  manifest, manifestSha256, reference: 'ticks',
  authorize: (principal, scope) => active && principal === actor && scope.reference === 'ticks' &&
    scope.manifestSha256 === manifestSha256 && Object.isFrozen(scope) && Object.isFrozen(scope.variables) };
const bind = overrides => createQueryService({ ...config, ...overrides });
const query = bind();
const request = (name, variables = {}) => ({ id: documents[name].id, variables });
const verify = request('verify');
let successes = 0, rejections = 0;
async function positive(name, variables, expected) {
  const start = performance.now();
  const res = await query(request(name, variables), actor);
  const ms = performance.now() - start;
  assert(!res.errors, JSON.stringify(res.errors));
  assert.deepEqual(JSON.parse(JSON.stringify(res.data)), { [name]: expected });
  assert.deepEqual(res.extensions, { readerSha256, providerSha256: config.providerSha256,
    manifestSha256, reference: 'ticks', id: documents[name].id, operation:
      'snapshot.' + (name === 'asOf' ? 'as-of' : name), schemaSha256:
      sha(readFileSync(new URL('./schema.graphql', import.meta.url))) });
  successes++;
  return ms;
}

async function reject(pending, code) {
  assert.deepEqual(await pending, { errors: [{ message: 'Query rejected', extensions: { code } }] });
  rejections++;
}

async function admission() {
  for (const overrides of [{ reference: '../ticks' }, { manifestSha256: '0'.repeat(64) },
    { storeFd: -1 }, { authorize: null }, { maxRows: 1000001 }])
    assert.throws(() => bind(overrides), { message: 'binding' });
  await reject(query(verify), 'denied');
  await reject(query(verify, {}), 'denied');
  await reject(bind({ authorize: () => { throw new Error(dir); } })(verify, actor), 'denied');
  await reject(bind({ authorize: async () => 'true' })(verify, actor), 'denied');
  await reject(query({ ...verify, id: 'f'.repeat(64) }, actor), 'unsupported');
  for (const req of [null, [], { ...verify, query: 'query { x: inspect { rows } }' },
    { ...verify, authorization: 'token' }, { ...verify, variables: { path: image } },
    { ...verify, variables: { __schema: true } }, { ...verify, variables: [] },
    request('asOf', {}), request('asOf', { ...asOf, maxAgeNs: null }),
    request('asOf', { ...asOf, exchangeNs: '9223372036854775808' }),
    request('scan', { ...scan, after: '6' }), request('scan', { ...scan, knownThrough: '6' }),
    ...[0, '1', 129, 1.5].map(first => request('scan', { ...scan, first })),
    ...[9, '0', '+9', ' 9', '09', '-0', '-1', '1e3', '18446744073709551616', '9'.repeat(500)]
      .map(requestId => request('receipt', { requestId }))])
    await reject(query(req, actor), 'invalid_input');
  const pending = query(verify, actor);
  await reject(query(verify, actor), 'busy');
  assert((await pending).data.verify);
  active = false;
  await reject(query(verify, actor), 'denied');
  active = true;
  await reject(bind({ maxRows: 4 })(verify, actor), 'capacity');
  await reject(bind({ readerSha256: '0'.repeat(64) })(verify, actor), 'reader_mismatch');
  await reject(bind({ providerSha256: '0'.repeat(64) })(verify, actor), 'provider_mismatch');
  const link = join(dir, 'link');
  symlinkSync(provider, link);
  await reject(bind({ provider: link })(verify, actor), 'provider_failure');
  const bad = join(dir, 'bad');
  writeFileSync(bad, '#!/bin/sh\n/bin/cat >/dev/null\necho secret >&2\necho invalid\n', { mode: 0o700 });
  await reject(bind({ provider: bad, providerSha256: sha(readFileSync(bad)) })(verify, actor),
    'provider_failure');
  for (const mode of [0o600, 0o720]) {
    chmodSync(bad, mode);
    await reject(bind({ provider: bad, providerSha256: sha(readFileSync(bad)) })(verify, actor),
      'provider_mismatch');
  }
}

try {
  const write = (...args) => execFileSync(writer, args, { cwd: dir });
  writeFileSync(join(dir, 'a.csv'), csv[0]);
  writeFileSync(join(dir, 'b.csv'), csv[1]);
  write('create', 'ticks.hive', '7', '1', '42');
  write('append', 'ticks.hive', '42', 'empty', '9', 'a.csv');
  write('append', 'ticks.hive', '42', firstRoot, '10', 'b.csv');
  chmodSync(image, 0o400);
  assert.equal(sha(readFileSync(image)), snapshot.imageSha256);
  for (const sample of cases) await positive(...sample);
  await positive('receipt', { requestId: '18446744073709551615' }, null);
  await positive('asOf', { ...asOf, knownThrough: '2' }, rows[0]);
  await positive('asOf', { exchangeNs: '85', knownThrough: '3' }, null);
  await positive('asOf', { exchangeNs: '85', knownThrough: '4', maxAgeNs: '5' }, rows[3]);
  await positive('asOf', { exchangeNs: '85', knownThrough: '4', maxAgeNs: '4' }, null);
  await positive('asOf', { ...asOf, exchangeNs: '-9223372036854775808' }, null);
  await positive('asOf', { ...asOf, exchangeNs: '9223372036854775807' }, rows[4]);
  await positive('scan', { ...scan, after: '3' }, { items: rows.slice(3), hasMore: false });
  await positive('scan', { ...scan, after: '5' }, { items: [], hasMore: false });
  await positive('scan', { ...scan, first: 128, knownThrough: '2' },
    { items: rows.slice(0, 2), hasMore: false });
  await admission();

  const times = [];
  for (let i = 0; i < 100; i++) times.push(await positive(...cases[i % cases.length]));
  times.sort((a, b) => a - b);
  const bytes = readFileSync(image);
  assert.equal(sha(bytes), snapshot.imageSha256);
  chmodSync(image, 0o600);
  await reject(query(verify, actor), 'denied');
  bytes[bytes.length - 1] ^= 1;
  writeFileSync(image, bytes);
  chmodSync(image, 0o400);
  for (const [name, args] of cases)
    await reject(query(request(name, args), actor), 'image_mismatch');
  console.log(JSON.stringify({ adapter: 'graphql', platform: process.platform, arch: process.arch,
    node: process.version, successes, rejections, queries: times.length, p50_ms: times[49],
    p99_ms: times[98], max_ms: times[99], provider_sha256: config.providerSha256, reader_sha256: readerSha256 }));
  assert(times[98] <= 100, 'p99 exceeds 100 ms');
} finally {
  closeSync(storeFd);
  rmSync(dir, { recursive: true, force: true });
}
