// SPDX-License-Identifier: AGPL-3.0-only
import { createHash } from 'node:crypto';
import { constants, fstatSync } from 'node:fs';
import { lstat, open } from 'node:fs/promises';
import { isAbsolute } from 'node:path';
import { spawn } from 'node:child_process';

export const sha = bytes => createHash('sha256').update(bytes).digest('hex');
export class Fault extends Error {}
export function check(ok, code = 'provider_failure') {
  if (!ok) throw new Fault(code);
}

const hex = s => typeof s === 'string' && /^[0-9a-f]{64}$/.test(s);
const U64 = (1n << 64n) - 1n;
const I64 = 1n << 63n;
export function decimal(s, signed = false) {
  if (typeof s !== 'string' || s.length > 20 || !/^(0|-?[1-9][0-9]*)$/.test(s)) return false;
  const n = BigInt(s);
  return signed ? n >= -I64 && n < I64 : n >= 0n && n <= U64;
}

function identity(bytes, reference) {
  const lines = bytes.toString('latin1').split('\n');
  const names = ['protocol', 'reference', 'role', 'stream', 'epoch', 'file_id', 'generation',
    'bytes', 'rows', 'image_sha256', 'root_blake3', 'logical_blake3'];
  check(lines.length === names.length + 1 && lines.pop() === '', 'binding');
  const id = {};
  for (const [i, key] of names.entries()) {
    check(lines[i].startsWith(key + '='), 'binding');
    id[key] = lines[i].slice(key.length + 1);
  }
  check(id.protocol === 'sdv.hivedb.snapshot/1' && id.role === 'hivedb.d02.ticks' &&
    id.reference === reference && /^[a-z0-9_-]{1,64}$/.test(reference) &&
    names.slice(3, 9).every(k => decimal(id[k])) && names.slice(9).every(k => hex(id[k])), 'binding');
  if (id.rows !== '0') Object.assign(id, { first_arrival: '1', last_arrival: id.rows });
  return id;
}

function admitted({ manifest, manifestSha256, reference }, readerSha256) {
  check(typeof reference === 'string' && Buffer.isBuffer(manifest) && manifest.length <= 2048,
    'binding');
  const bytes = Buffer.from(manifest);
  check(sha(bytes) === manifestSha256, 'binding');
  const expected = { ...identity(bytes, reference), manifest_sha256: manifestSha256,
    reader_sha256: readerSha256, verified: true, provider: 'sdv-hivedb',
    provider_version: '0.2.0', reader_version: '0.1.0' };
  return { bytes, expected };
}

// Shared native launch policy for both read protocols. All options are host-bound.
export function pinnedProvider({ provider, providerSha256, storeFd }, common, query = false) {
  check(typeof provider === 'string' && isAbsolute(provider) && hex(providerSha256) &&
    Number.isInteger(storeFd) &&
    storeFd >= 3 && fstatSync(storeFd).isDirectory(), 'binding');
  return async function pinned(start) {
    const file = await open(provider, constants.O_RDONLY | constants.O_NOFOLLOW | constants.O_NONBLOCK);
    try {
      const stats = await file.stat({ bigint: true });
      check(stats.isFile() && stats.size > 0n && stats.size <= 33554432n &&
        (stats.mode & 0o022n) === 0n && (stats.mode & 0o111n) !== 0n &&
        sha(await file.readFile()) === providerSha256, 'provider_mismatch');
      const sameFile = async () => {
        const now = await lstat(provider, { bigint: true });
        check(['dev', 'ino', 'size', 'mode', 'mtimeNs', 'ctimeNs'].every(k => now[k] === stats[k]),
          'provider_mismatch');
      };
      await sameFile();
      // Linux executes the exact open file. Never fall back to the path if procfs fails.
      const linux = process.platform === 'linux';
      const stdio = ['pipe', 'pipe', query ? 'pipe' : 'ignore', storeFd];
      if (linux) stdio.push(file.fd);
      // Arrow can log optional CPU probe warnings before main on sandboxed hosts.
      // Inherit no host variables and still refuse stderr on a companion success.
      const env = query ? { GLOG_minloglevel: '2' } : {};
      const launch = (op, tail, timeout) => spawn(linux ? '/proc/self/fd/4' : provider,
        [op, ...common, ...tail], { env, stdio, timeout, killSignal: 'SIGKILL' });
      const result = await start(launch);
      await sameFile();
      return result;
    } finally {
      await file.close();
    }
  };
}

// Host grants the directory descriptor and authenticates the detached pins. No request
// carries a path. Copy the manifest once and verify the selected binary before each launch.
export function bind({ provider, providerSha256, storeFd, reference, readerSha256,
  manifest, manifestSha256, maxBytes = 67108864, maxRows = 1000000, maxGenerations = 4096 }) {
  check(hex(readerSha256) && typeof reference === 'string', 'binding');
  const limits = [maxBytes, maxRows, maxGenerations];
  check(limits.every((v, i) => Number.isSafeInteger(v) && v >= 0 &&
    v <= [67108864, 1000000, 4096][i]), 'binding');
  const { bytes, expected } = admitted({ manifest, manifestSha256, reference }, readerSha256);
  const common = ['--store-fd', '3', '--reference', reference, '--manifest-sha256',
    manifestSha256, '--reader-sha256', readerSha256, '--limits', ...limits.map(String)];
  const pinned = pinnedProvider({ provider, providerSha256, storeFd }, common);
  function validated(response, operation, args, binding = expected) {
    const header = { ...binding, operation, ...args };
    const extra = { 'snapshot.receipt': ['receipt'], 'snapshot.as-of': ['row'],
      'snapshot.scan': ['items', 'has_more'] }[operation] ?? [];
    check(Object.keys(response).length === Object.keys(header).length + extra.length &&
      extra.every(k => Object.hasOwn(response, k)));
    for (const [key, value] of Object.entries(header)) check(response[key] === value);
    return response;
  }
  return {
    extension: Object.freeze({ reference, manifestSha256, providerSha256, readerSha256 }),
    async invoke(operation, args) {
      const tail = Object.entries(args).flatMap(([k, v]) => ['--' + k.replaceAll('_', '-'), v]);
      const response = await pinned(launch => native(launch(operation, tail, 5000), bytes));
      return validated(response, operation, args);
    },
    async openSession(following = false) {
      let pipe;
      try {
        const start = following ? 'snapshot.follow' : 'snapshot.session';
        const ready = await pinned(async launch => {
          // Bound the lock lifetime even if the host stops issuing requests.
          pipe = channel(launch(start, [], following ? 60000 : 0));
          const reply = await pipe.exchange(Buffer.concat([Buffer.from(bytes.length + '\n'), bytes]));
          return validated(reply, start, {});
        });
        check(!pipe.closed);
        let count = 0, current = expected;
        const references = new Set([reference]);
        return {
          ready,
          close: pipe.close,
          get closed() { return pipe.closed; },
          async advance(input, authorize) {
            check(following, 'unsupported');
            check(references.size <= 32, 'capacity');
            // Copy and check the exact detached candidate before awaiting host approval.
            const { bytes, expected: next } = admitted(input, readerSha256);
            check(!references.has(next.reference) &&
              ['stream', 'epoch', 'file_id'].every(k => current[k] === next[k]) &&
              BigInt(next.generation) > BigInt(current.generation) && BigInt(next.rows) > BigInt(current.rows),
              'lineage_mismatch');
            await authorize(next);
            const line = ['advance', next.reference, next.manifest_sha256, bytes.length].join(' ');
            const reply = await pipe.exchange(Buffer.concat([Buffer.from(line + '\n'), bytes]));
            // Publish only after the native receipt and row prefix check, then validate
            // the entire reply against the new pins before using them for any lookup.
            const result = validated(reply, 'snapshot.advance', {}, next);
            current = next;
            references.add(next.reference);
            count = 0;
            return result;
          },
          async invoke(operation, args) {
            check(operation === 'snapshot.as-of', 'unsupported');
            check(count < 4096, 'capacity');
            const request = [args.exchange_ns, args.known_through, args.max_age_ns ?? '-'];
            const reply = await pipe.exchange(request.join(' ') + '\n');
            const result = validated(reply, operation, args, current);
            if (++count === 4096 && !following) check(await pipe.close());
            return result;
          }
        };
      } catch (cause) {
        await pipe?.close();
        throw cause instanceof Fault ? cause : new Fault('provider_failure');
      }
    }
  };
}

const errors = new Set(['invalid_input', 'unsupported', 'reader_mismatch', 'manifest_mismatch',
  'reference_mismatch', 'denied', 'busy', 'changed', 'capacity', 'image_mismatch',
  'snapshot_mismatch', 'lineage_mismatch', 'corrupt', 'degraded', 'uncommitted_tail', 'io', 'internal']);

// One outstanding exchange. A partial line never advances the deadline, and
// unsolicited bytes, duplicate frames and truncated replies poison the session.
function channel(child) {
  let pending, closing = false, failed = false, shutdown;
  const exited = new Promise(resolve => child.once('close', code => {
    clearTimeout(shutdown);
    if (!closing || pending || code !== 0) abort();
    resolve(!failed);
  }));
  function abort(code = 'provider_failure') {
    failed = true;
    if (pending) {
      clearTimeout(pending.timer);
      pending.reject(new Fault(code));
      pending = undefined;
    }
    if (child.exitCode === null && child.signalCode === null) child.kill('SIGKILL');
  }
  for (const stream of [child, child.stdin, child.stdout]) stream.on('error', () => abort());
  child.stdout.on('data', chunk => {
    if (!pending || pending.line.length + chunk.length > 32768) return abort();
    pending.line += chunk.toString('latin1');
    const lf = pending.line.indexOf('\n');
    if (lf < 0) return;
    try {
      check(lf === pending.line.length - 1);
      const result = JSON.parse(pending.line);
      check(JSON.stringify(result) + '\n' === pending.line);
      if (result.verified === false && errors.has(result.error)) return abort(result.error);
      check(result.verified === true);
      clearTimeout(pending.timer);
      pending.resolve(result);
      pending = undefined;
    } catch {
      abort();
    }
  });
  return {
    get closed() { return closing || failed; },
    exchange(input) {
      check(!closing && !failed, 'closed');
      check(!pending, 'busy');
      return new Promise((resolve, reject) => {
        pending = { resolve, reject, line: '', timer: setTimeout(() => abort('timeout'), 5000) };
        child.stdin.write(input);
      });
    },
    close() {
      if (!closing && !failed) {
        closing = true;
        shutdown = setTimeout(() => abort(), 5000);
        if (pending) abort();
        else child.stdin.end();
      }
      return exited;
    }
  };
}

export function native(child, bytes, query = false) {
  const cap = query ? 262144 : 32768;
  return new Promise((resolve, reject) => {
    const chunks = [];
    let length = 0;
    const failed = () => reject(new Fault('provider_failure'));
    child.on('error', failed);
    let diagnostic = false;
    if (query) {
      child.stderr.on('data', () => { diagnostic = true; child.kill('SIGKILL'); });
      child.stderr.on('error', failed);
    }
    // A rejected pin may close stdin before the manifest is sent. Preserve the
    // provider's failure code in that case, but never accept a short success.
    let writeError = false;
    child.stdin.on('error', () => { writeError = true; });
    child.stdout.on('error', failed);
    child.stdout.on('data', chunk => {
      length += chunk.length;
      if (length > cap) child.kill('SIGKILL');
      else chunks.push(chunk);
    });
    child.on('close', code => {
      try {
        check(!diagnostic && length <= cap);
        const wire = Buffer.concat(chunks).toString('utf8');
        const result = JSON.parse(wire);
        check(JSON.stringify(result) + '\n' === wire);
        if (!query && code === 1 && result.verified === false && errors.has(result.error))
          return reject(new Fault(result.error));
        check(!writeError && code === 0 && (query || result.verified === true));
        resolve(result);
      } catch {
        failed();
      }
    });
    child.stdin.end(bytes);
  });
}
