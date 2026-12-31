// Copyright (c) 2026 QuanuX
// SPDX-License-Identifier: AGPL-3.0-only
// Compare both clients against a new, disposable two-generation store.
import assert from 'node:assert/strict';
import { execFileSync } from 'node:child_process';
import { constants, closeSync, mkdtempSync, openSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, isAbsolute } from 'node:path';
import { createQueryService, documents } from './index.js';
import { sha } from './provider.js';

const [provider, writer, cli] = process.argv.slice(2);
assert([provider, writer, cli].every(p => p && isAbsolute(p)));
const cwd = mkdtempSync(join(tmpdir(), 'sdv-quote-'));
const storeFd = openSync(cwd, constants.O_RDONLY | constants.O_DIRECTORY);
try {
  const write = (...args) => execFileSync(writer, args, { cwd, encoding: 'utf8' }).trim();
  const root = text => /root=([a-f0-9]{64})$/.exec(text)[1];
  const price = '+00100.005700031000';
  write('record-create', 'records', '7', '1', '901');
  writeFileSync(join(cwd, 'row.tsv'), '1\t' + price + '\n2\t\n4\t-0.0000\n');
  const first = root(write('append-wide', 'records', '901', 'empty', '55', '5', '5', '4', 'row.tsv'));
  writeFileSync(join(cwd, 'row.tsv'), '1\t0.01\n');
  const last = root(write('append-wide', 'records', '901', first, '56', '6', '6', '1', 'row.tsv'));
  // Locally constructed synthetic input. A deployment needs independently authenticated pins.
  const manifest = Buffer.from('protocol=hivedb.query/1\nreference=example\nrecords=901:2:' + last + '\n');
  const providerSha256 = sha(readFileSync(provider)), manifestSha256 = sha(manifest);
  const actor = {};
  let enabled = true;
  const query = createQueryService({ protocol: 'hivedb.query/1', reference: 'example',
    provider, providerSha256, manifest, manifestSha256, storeFd,
    authorize: (principal, scope) => enabled && principal === actor && scope.operation === 'record'
      && scope.reference === 'example' && scope.manifestSha256 === manifestSha256 });
  const request = position => ({ id: documents.record.id, variables: { sequence: '1', position } });
  for (const [position, expected] of [['1', price], ['2', ''], ['3', null], ['4', '-0.0000']]) {
    const result = await query(request(position), actor);
    assert(!result.errors, JSON.stringify(result.errors));
    const row = result.data.record;
    const cliRow = JSON.parse(execFileSync(cli, ['sdv', 'hive', 'record', '--json', '--provider', provider,
      '--provider-sha256', providerSha256, '--store-fd', '3', '--manifest-sha256', manifestSha256,
      '--reference', 'example', '--sequence', '1', '--position', position],
      { input: manifest, stdio: ['pipe', 'pipe', 'pipe', storeFd], encoding: 'utf8' })).result;
    for (const field of ['sequence', 'position', 'state', 'requestId', 'receiptGeneration', 'receiptRootBlake3',
      'generation', 'rootBlake3', 'valueHex', 'valueText']) assert.equal(row[field], cliRow[field], field);
    assert.equal(row.valueText, expected);
    assert.equal(row.valueHex, expected === null ? null : Buffer.from(expected).toString('hex'));
    assert.equal(row.receiptRootBlake3, first);
    assert.equal(row.rootBlake3, last);
  }
  enabled = false;
  const denied = await query(request('1'), actor);
  assert(!denied.data && denied.errors?.length === 1);
  console.log('GraphQL and qxctl agree on the original quote, empty field, null, negative zero and historical receipts.');
} finally {
  closeSync(storeFd);
  rmSync(cwd, { recursive: true, force: true });
}
