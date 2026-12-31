// SPDX-License-Identifier: AGPL-3.0-only
// Generate a fresh directory with ../tests/companion-fixture.sh.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { closeSync, constants, mkdirSync, mkdtempSync, openSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { createQueryService, documents, openAsOfSession } from './index.js';
import { sha } from './provider.js';
import { querySDL } from './query.js';

const [provider, directory, file, writer, lakeTool] = process.argv.slice(2);
const manifest = readFileSync(file);
const storeFd = openSync(directory, constants.O_RDONLY | constants.O_DIRECTORY);
const dir = mkdtempSync(join(tmpdir(), 'hive-query-graphql-'));
const actor = {};
const protocol = 'hivedb.query/1', reference = 'example', manifestSha256 = sha(manifest);
const providerSha256 = sha(readFileSync(provider));
const config = { provider, providerSha256, storeFd, protocol, reference, manifest, manifestSha256,
  authorize: (principal, scope) => principal === actor && scope.protocol === protocol &&
    scope.reference === reference && scope.schemaSha256 === sha(querySDL) &&
    Object.isFrozen(scope) && Object.isFrozen(scope.variables) };
const bind = overrides => createQueryService({ ...config, ...overrides });
const call = (name, variables = {}) => ({ id: documents[name].id, variables });
const query = bind();
let successes = 0, rejections = 0;
async function get(name, variables) {
  const res = await query(call(name, variables), actor);
  assert(!res.errors, JSON.stringify(res.errors));
  assert.deepEqual(res.extensions, { protocol, reference, providerSha256, manifestSha256,
    schemaSha256: sha(querySDL), id: documents[name].id, operation:
      ({ vectorSearch: 'vector-search', lakeScan: 'lake-scan' })[name] ?? name });
  successes++;
  return JSON.parse(JSON.stringify(res.data[name]));
}
async function reject(pending, code = 'invalid_input') {
  assert.deepEqual(await pending, { errors: [{ message: 'Query rejected', extensions: { code } }] });
  rejections++;
}

const prices = ['100.005700', '100.005700031', '100.0057', '+000.0004000', '-0.0000'];
const vector = { metric: 'euclidean', exchangeNs: '14', knownThrough: '5', limit: 2, point: '1=101,2=102' };
const record = { sequence: '1', position: '1' };
const lake = { first: '1', last: '5' };
const schemaIDs = {
  inspect: '88c98136e3d00e78302a73f6f89a788d85609cede86de78e9963983a186d0531',
  verify: '58ca413417ffc405147e68bdeb4472072bdbe30e29a8dbe4a1fd9b69aa4de7a8',
  receipt: '485c7f511e40f330aa0eb6c2a9db394307c22312c8526cd6dc41eccf48e2df68',
  asOf: '6b6edf327518abbef878c99eda21e1547af656a39f94c233cf3d1cda71d5a8c3',
  scan: '15536658a8304d3e5e9556b85d1289086b0399c2f911702bd0aca587aaf4781d'
};

async function admission() {
  for (const [key, id] of Object.entries(schemaIDs)) assert.equal(documents[key].id, id);
  const original = manifest.toString();
  const withManifest = s => ({ manifest: Buffer.from(s), manifestSha256: sha(s) });
  for (const override of [{ provider: 'hive-query' }, { storeFd: -1 }, { protocol: 'unknown' },
    { reference: '../example' }, { manifestSha256: '0'.repeat(64) }, { authorize: null },
    withManifest(original.slice(0, -1)), withManifest(original.replace('records=901:', 'records=0901:')),
    withManifest(original.replace('lake=1:', 'lake=0:')), withManifest(original + 'unknown=0\n'),
    withManifest(original + 'plugins=' + 'f'.repeat(64) + '\n')])
    assert.throws(() => bind(override), { message: 'binding' });
  await assert.rejects(openAsOfSession(config, actor), { message: 'binding' });
  const caps = call('capabilities');
  await reject(query(caps), 'denied');
  await reject(query(caps, {}), 'denied');
  await reject(bind({ authorize: () => 1 })(caps, actor), 'denied');
  await reject(bind({ authorize: () => { throw new Error(directory); } })(caps, actor), 'denied');
  await reject(bind({ providerSha256: '0'.repeat(64) })(caps, actor), 'provider_mismatch');
  await reject(bind(withManifest(original.replace(/^records=.*\n/m, '')))(call('record', record), actor), 'unsupported');
  await reject(query(call('inspect'), actor), 'unsupported');
  await reject(query({ ...caps, query: '{ capabilities { operations } }' }, actor));
  await reject(query(call('plugins', { provider }), actor));
  await reject(query(call('record', { ...record, path: file }), actor));
  for (const sequence of ['0', '01', '1e3', -1, '+1', '18446744073709551616'])
    await reject(query(call('record', { ...record, sequence }), actor));
  for (const position of ['-1', 1, '9223372036854775808'])
    await reject(query(call('record', { ...record, position }), actor));
  for (const bad of [{ first: '0' }, { first: '6' }, { last: '129' }, { first: 1 }])
    await reject(query(call('lakeScan', { ...lake, ...bad }), actor));
  for (const bad of [{ exchangeNs: '9223372036854775808' }, { metric: 'dot' }, { knownThrough: '0' },
    { limit: 0 }, { limit: 33 }, { limit: '1' }, ...['', '1=100.005700', '1=0,1=1', '2=0,1=1',
      '1=9223372036854775808', '1=-0', '1=1,', '1=1\n', 'abc', '0=1',
      Array.from({ length: 65 }, (_, i) => (i + 1) + '=0').join(',')].map(point => ({ point }))])
    await reject(query(call('vectorSearch', { ...vector, ...bad }), actor));
}

// Synthetic bad replies use an isolated test executable. Its hash changes with
// each frame. No test input is interpolated as an executable command.
function fixtureReply(reply, extra = '') {
  const script = join(dir, 'wire');
  const bytes = '#!/bin/sh\n/bin/cat >/dev/null\n/bin/cat <<\'END\'\n' +
    JSON.stringify(reply) + '\nEND\n' + extra;
  writeFileSync(script, bytes, { mode: 0o700 });
  return bind({ provider: script, providerSha256: sha(bytes) });
}
async function validation(wide, catalog, search, page) {
  const { valueText, ...row } = wide;
  const envelope = { protocol, reference, manifestSha256, operation: 'record', args: ['1', '1'], result: row };
  const req = call('record', record);
  const invalid = (change, r = req) =>
    reject(fixtureReply({ ...envelope, ...change })(r, actor), 'provider_failure');
  for (const change of [{ args: ['1', '2'] }, { extra: true }, { reference: 'another' },
    { manifestSha256: 'f'.repeat(64) }, { operation: 'plugins' }]) await invalid(change);
  for (const change of [{ state: 'empty' }, { state: 'null' }, { valueHex: 'ab1' }, { valueHex: 'FF' },
    { valueHex: '00'.repeat(65537) }, { lastSeq: '0' }, { receiptGeneration: '3' }, { width: '0' },
    { rootBlake3: '0'.repeat(64) }, { firstSeq: '2' }, { extra: true }])
    await invalid({ result: { ...row, ...change } });
  await reject(fixtureReply(envelope, 'echo secret >&2\n')(req, actor), 'provider_failure');
  for (const [valueHex, expected] of [['ff', null], ['efbbbf31', '\uFEFF1'], ['00'.repeat(65536), '\0'.repeat(65536)]]) {
    const res = await fixtureReply({ ...envelope, result: { ...row, valueHex } })(req, actor);
    assert.equal(res.data.record.valueHex, valueHex);
    assert.equal(res.data.record.valueText, expected);
  }
  await invalid({ operation: 'capabilities', args: [], result: { operations: ['capabilities', 'record', 'record'] } },
    call('capabilities'));
  await invalid({ operation: 'plugins', args: [], result: { ...catalog, components: [] } }, call('plugins'));
  await invalid({ operation: 'lake-scan', args: ['1', '5'], result: { ...page, rows: page.rows.slice(1) } },
    call('lakeScan', lake));
  for (const hit of [{ distance: 'Infinity' }, { last: '6' }])
    await invalid({ operation: 'vector-search', args: ['euclidean', '14', '5', '2', '1=101,2=102'],
      result: { ...search, hits: [{ ...search.hits[0], ...hit }] } }, call('vectorSearch', vector));
}

// Optional second native store. Verify FIX, binary data and coordinates beyond
// JavaScript's safe integer range through the same host boundary as live queries.
async function binaryRecords() {
  const run = (bin, ...args) => execFileSync(bin, args, { cwd: dir, encoding: 'utf8',
    env: { GLOG_minloglevel: '2' } }).trim();
  const fix = Buffer.from('8=FIX.4.4\x019=5\x0135=0\x0110=163\x01');
  const position = '9223372036854775807';
  writeFileSync(join(dir, 'input.fix'), fix);
  writeFileSync(join(dir, 'fields.tsv'), Buffer.from(position + '\t\xff\x00\n', 'latin1'));
  run(writer, 'record-create', 'records', '7', '1', '42');
  const root1 = run(writer, 'append-fix', 'records', '42', 'empty', '1', '1000', '-', 'input.fix').split('root=')[1];
  const root2 = run(writer, 'append-wide', 'records', '42', root1, '2', '1001', '-', position, 'fields.tsv')
    .split('root=')[1];
  mkdirSync(join(dir, 'lake'));
  const pin = run(lakeTool, 'publish', 'records', 'lake', 'records', '1', '42', root2).split('pin=')[1];
  const bytes = Buffer.from('protocol=' + protocol + '\nreference=example\nrecords=42:2:' + root2 +
    '\nlake=1:' + pin + ':records\n');
  const fd = openSync(dir, constants.O_RDONLY | constants.O_DIRECTORY);
  try {
    const read = bind({ manifest: bytes, manifestSha256: sha(bytes), storeFd: fd });
    bytes.fill(0); // The host's mutable input cannot redirect an admitted binding.
    const get = async (name, variables) => {
      const res = await read(call(name, variables), actor);
      assert(!res.errors, JSON.stringify(res.errors));
      successes++;
      return res.data[name];
    };
    assert.deepEqual((await get('capabilities')).operations, ['capabilities', 'record', 'lake-scan']);
    const heartbeat = await get('record', { sequence: '1', position: '0' });
    assert.equal(heartbeat.state, 'fix');
    assert.equal(heartbeat.valueHex, fix.toString('hex'));
    assert.equal(heartbeat.receiptRootBlake3, root1);
    const binary = await get('record', { sequence: '2', position });
    assert.equal(binary.width, position);
    assert.equal(binary.valueHex, 'ff00');
    assert.equal(binary.valueText, null);
    const page = await get('lakeScan', { first: '1', last: '1' });
    assert.equal(page.kind, 'records');
    assert.equal(page.rows[0].dataHex, heartbeat.valueHex);
    await reject(read(call('record', record), actor), 'provider_failure');
    await reject(read(call('plugins'), actor), 'unsupported');
  } finally {
    closeSync(fd);
  }
}

try {
  await admission();
  const pending = query(call('capabilities'), actor);
  await reject(query(call('capabilities'), actor), 'busy');
  assert((await pending).data.capabilities);
  const operations = (await get('capabilities')).operations;
  assert.deepEqual(operations, ['capabilities', 'record', 'vector-search', 'lake-scan', 'plugins']);
  const catalog = await get('plugins');
  const source = readFileSync(join(directory, 'plugins/catalog.tsv'), 'utf8');
  assert.equal(catalog.catalogSha256, sha(source));
  assert.equal(catalog.components.map(c => c.name + '\t' + c.revision + '\n').join(''), source);
  const fields = [];
  for (const [index, price] of prices.entries()) {
    const field = await get('record', { sequence: String(index + 1), position: '1' });
    assert.equal(field.state, 'value');
    assert.equal(field.valueHex, Buffer.from(price).toString('hex'));
    assert.equal(field.valueText, price);
    assert.equal(field.requestId, '55');
    assert.equal(field.receiptGeneration, '1');
    assert.equal(field.receiptRootBlake3, fields[0]?.receiptRootBlake3 ?? field.receiptRootBlake3);
    fields.push(field);
  }
  for (const [position, state, text] of [['1', 'empty', ''], ['2', 'null', null], ['3', 'value', 'xyz']]) {
    const field = await get('record', { sequence: '6', position });
    assert.equal(field.state, state);
    assert.equal(field.valueText, text);
    assert.equal(field.requestId, '56');
  }
  const search = await get('vectorSearch', vector);
  assert.deepEqual(search.hits, [{ first: '1', last: '2', distance: '0' }, { first: '4', last: '5', distance: '0' }]);
  const page = await get('lakeScan', lake);
  assert.deepEqual(page.rows.map(r => Buffer.from(r.dataHex, 'hex').toString('utf8')),
    ['1\t10\t10\t101', '2\t11\t11\t102', '3\t12\t12\t103', '4\t13\t13\t101', '5\t15\t14\t102']);
  await validation(fields[0], catalog, search, page);
  if (writer || lakeTool) await binaryRecords();
  console.log(JSON.stringify({ protocol, operations, nativeChecks: successes, rejections,
    binaryRecords: Boolean(writer), components: catalog.components.length, exactQuotes: fields.map(f => f.valueText),
    receiptRootBlake3: fields[0].receiptRootBlake3, manifestSha256, providerSha256 }));
} finally {
  closeSync(storeFd);
  rmSync(dir, { recursive: true });
}
