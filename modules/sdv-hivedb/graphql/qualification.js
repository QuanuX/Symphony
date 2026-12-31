// SPDX-License-Identifier: AGPL-3.0-only
import assert from 'node:assert/strict';
import { closeSync, constants, openSync, readFileSync } from 'node:fs';
import { join } from 'node:path';
import { createQueryService, documents } from './index.js';
import { sha } from './provider.js';

const [provider, readerSha256, dir] = process.argv.slice(2);
const storeFd = openSync(join(dir, 'store'), constants.O_RDONLY | constants.O_DIRECTORY);
const providerSha256 = sha(readFileSync(provider));
const manifest = readFileSync(join(dir, 'ticks.manifest'));
const manifestSha256 = '3b187f6dcd27deccf6c610fa73d9672b76cca6f46b5f45198b9aa6a7e5dd45c4';
const actor = {};
const run = createQueryService({ provider, providerSha256, readerSha256, manifest, manifestSha256,
  storeFd, reference: 'ticks', authorize: (principal, scope) =>
    principal === actor && scope.manifestSha256 === manifestSha256 &&
    ['snapshot.scan', 'snapshot.as-of'].includes(scope.operation) });
const tick = t => t && ({ arrivalSeq: t.arrival_seq, ingressNs: t.ingress_ns,
  exchangeNs: t.exchange_ns, value: t.value });

async function measure(name, path) {
  const cases = JSON.parse(readFileSync(join(dir, path)));
  assert.equal(cases.length, 100);
  const times = [];
  let hits = 0;
  for (const c of cases) {
    const variables = name === 'asOf' ?
      { exchangeNs: c.exchange_ns, knownThrough: c.known_through,
        ...(c.max_age_ns === undefined ? {} : { maxAgeNs: c.max_age_ns }) } :
      { after: c.after, knownThrough: c.known_through, first: Number(c.first) };
    const expected = name === 'asOf' ? tick(c.row) :
      { items: c.items.map(tick), hasMore: c.has_more };
    if (name === 'scan') assert.equal(expected.items.length, 128);
    const start = performance.now();
    const result = await run({ id: documents[name].id, variables }, actor);
    times.push(performance.now() - start);
    assert(!result.errors, JSON.stringify(result.errors));
    assert.equal(result.extensions.manifestSha256, manifestSha256);
    assert.deepEqual(JSON.parse(JSON.stringify(result.data)), { [name]: expected });
    if (expected) hits++;
  }
  times.sort((a, b) => a - b);
  console.log(JSON.stringify({ adapter: 'graphql', platform: process.platform, arch: process.arch,
    node: process.version, operation: name, rows: 65536, queries: times.length, hits, p50_ms: times[49],
    p99_ms: times[98], max_ms: times[99], manifest_sha256: manifestSha256, provider_sha256: providerSha256 }));
  return times[98];
}

try {
  const lookup = await measure('asOf', 'expected.json');
  const page = await measure('scan', 'scan.json');
  assert(Math.max(lookup, page) <= 100, 'p99 exceeds 100 ms');
} finally {
  closeSync(storeFd);
}
