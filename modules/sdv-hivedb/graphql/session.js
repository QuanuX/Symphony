// SPDX-License-Identifier: AGPL-3.0-only
import assert from 'node:assert/strict';
import { closeSync, constants, openSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { documents, openAsOfSession } from './index.js';
import { sha } from './provider.js';

const [provider, readerSha256, dir] = process.argv.slice(2);
const providerSha256 = sha(readFileSync(provider));
const manifest = readFileSync(join(dir, 'ticks.manifest'));
const manifestSha256 = '3b187f6dcd27deccf6c610fa73d9672b76cca6f46b5f45198b9aa6a7e5dd45c4';
const cases = JSON.parse(readFileSync(join(dir, 'expected.json'))).map(c => ({
  request: { id: documents.asOf.id, variables: {
    exchangeNs: c.exchange_ns, knownThrough: c.known_through,
    ...(c.max_age_ns === undefined ? {} : { maxAgeNs: c.max_age_ns })
  } },
  result: c.row === null ? null : { arrivalSeq: c.row.arrival_seq, ingressNs: c.row.ingress_ns,
    exchangeNs: c.row.exchange_ns, value: c.row.value }
}));
assert.equal(cases.length, 100);
const storeFd = openSync(join(dir, 'store'), constants.O_RDONLY | constants.O_DIRECTORY);
const actor = {};
let authorized = 0, active = true;
const config = { provider, providerSha256, readerSha256, manifest, manifestSha256,
  storeFd, reference: 'ticks', authorize: (principal, scope) => {
    authorized++;
    return active && principal === actor && scope.id === documents.asOf.id &&
      scope.manifestSha256 === manifestSha256 && Object.isFrozen(scope.variables) &&
      (scope.operation === 'snapshot.session' ||
        (scope.operation === 'snapshot.as-of' && scope.session.rows === '65536'));
  } };
const open = options => openAsOfSession({ ...config, ...options }, actor);

async function measure() {
  const start = performance.now();
  const session = await open();
  const openMs = performance.now() - start;
  const times = [];
  let hits = 0;
  try {
    assert(Object.isFrozen(session.identity.session));
    assert.equal(session.identity.manifestSha256, manifestSha256);
    assert.equal(session.identity.session.generation, '2');
    assert.equal(session.identity.session.rows, '65536');
    for (let i = 0; i < 1000; i++) {
      const { request, result } = cases[i % cases.length];
      const before = performance.now();
      const res = await session.query(request, actor);
      times.push(performance.now() - before);
      assert(!res.errors, JSON.stringify(res.errors));
      assert.equal(res.extensions.session, session.identity.session);
      assert.equal(res.extensions.manifestSha256, manifestSha256);
      assert.deepEqual(JSON.parse(JSON.stringify(res.data)), { asOf: result });
      if (result) hits++;
    }
    assert.equal(authorized, times.length + 1);
    assert.equal(session.closed, false);
  } finally {
    assert.equal(await session.close(), true);
  }
  assert.equal(await session.close(), true);
  assert.equal(session.closed, true);
  await rejected(session.query(cases[0].request, actor), 'closed');
  const firstMs = times[0];
  assert.equal(hits, 800);
  times.sort((a, b) => a - b);
  return { adapter: 'graphql', platform: process.platform, arch: process.arch,
    node: process.version, operation: 'asOf', mode: 'session', rows: 65536,
    open_ms: openMs, first_ms: firstMs, queries: times.length, hits, p50_ms: times[499],
    p95_ms: times[949], p99_ms: times[989], max_ms: times[999],
    manifest_sha256: manifestSha256, provider_sha256: providerSha256, reader_sha256: readerSha256 };
}

async function rejected(pending, code) {
  assert.deepEqual(await pending, { errors: [{ message: 'Query rejected', extensions: { code } }] });
}

async function qualification() {
  const { request } = cases[0];
  await assert.rejects(open({ authorize: () => false }), { message: 'denied' });
  await assert.rejects(open({ providerSha256: '0'.repeat(64) }), { message: 'provider_mismatch' });
  await assert.rejects(open({ maxRows: 65535 }), { message: 'capacity' });
  for (const [req, principal, reason] of [
    [{ id: documents.verify.id, variables: {} }, actor, 'unsupported'],
    [{ ...request, query: documents.asOf.source }, actor, 'invalid_input'],
    [{ ...request, variables: { ...request.variables, knownThrough: '65537' } }, actor, 'invalid_input'],
    [request, {}, 'denied'],
    [request, actor, 'denied']
  ]) {
    const session = await open();
    try {
      const pending = session.query(request, actor);
      await rejected(session.query(request, actor), 'busy');
      assert(!(await pending).errors);
      if (reason === 'denied' && principal === actor) active = false;
      await rejected(session.query(req, principal), reason);
      assert.equal(session.closed, true);
      await rejected(session.query(request, actor), 'closed');
    } finally {
      active = true;
      await session.close();
    }
  }
  const session = await open();
  try {
    for (let i = 0; i < 4096; i++) {
      const sample = cases[i % cases.length];
      const answer = await session.query(sample.request, actor);
      assert(!answer.errors, JSON.stringify(answer.errors));
      assert.deepEqual(JSON.parse(JSON.stringify(answer.data)), { asOf: sample.result });
    }
    assert.equal(session.closed, true);
    await rejected(session.query(request, actor), 'closed');
  } finally {
    assert.equal(await session.close(), true);
  }
}

try {
  const stats = await measure();
  await qualification();
  console.log(JSON.stringify(stats));
  assert(stats.p99_ms <= 5, 'session p99 exceeds 5 ms');
} finally {
  closeSync(storeFd);
}
