// SPDX-License-Identifier: AGPL-3.0-only
// Persisted hivedb.query/1 plans. The host binds one provider, directory and grant.
import { check, decimal, native, pinnedProvider, sha } from './provider.js';

export const queryProtocol = 'hivedb.query/1';

// This SDL is versioned separately to preserve the exact snapshot/1 schema and IDs.
export const querySDL = `
type Query {
  capabilities: Capabilities!
  plugins: Catalog!
  record(sequence: String!, position: String!): RecordField!
  vectorSearch(metric: Metric!, exchangeNs: String!, knownThrough: String!, limit: Int!, point: String!): Search!
  lakeScan(first: String!, last: String!): LakePage!
}
type Capabilities { operations: [String!]! }
type Catalog { catalogSha256: String!, components: [Component!]! }
type Component { name: String!, revision: String! }
type RecordField {
  fileId: String!, generation: String!, rootBlake3: String!
  sequence: String!, position: String!, width: String!, state: String!
  valueHex: String, valueText: String
  requestId: String!, receiptGeneration: String!, firstSeq: String!, lastSeq: String!, receiptRootBlake3: String!
}
enum Metric { manhattan euclidean cosine normalized }
type Search { pin: String!, hits: [Hit!]! }
type Hit { first: String!, last: String!, distance: String! }
type LakePage { version: String!, pin: String!, kind: String!, rows: [LakeRow!]! }
type LakeRow { arrival: String!, dataHex: String! }
`;

const recordKeys = ['fileId', 'generation', 'rootBlake3', 'sequence', 'position', 'width', 'state',
  'valueHex', 'requestId', 'receiptGeneration', 'firstSeq', 'lastSeq', 'receiptRootBlake3'];
export const querySources = {
  capabilities: 'query Capabilities { capabilities { operations } }',
  record: 'query Record($sequence: String!, $position: String!) { ' +
    'record(sequence: $sequence, position: $position) { ' + recordKeys.join(' ') + ' valueText } }',
  vectorSearch: 'query VectorSearch($metric: Metric!, $exchangeNs: String!, $knownThrough: String!, ' +
    '$limit: Int!, $point: String!) { vectorSearch(metric: $metric, exchangeNs: $exchangeNs, ' +
    'knownThrough: $knownThrough, limit: $limit, point: $point) { pin hits { first last distance } } }',
  lakeScan: 'query LakeScan($first: String!, $last: String!) { lakeScan(first: $first, last: $last) ' +
    '{ version pin kind rows { arrival dataHex } } }',
  plugins: 'query Plugins { plugins { catalogSha256 components { name revision } } }'
};
export const operations = Object.freeze({
  capabilities: 'capabilities', record: 'record', vectorSearch: 'vector-search',
  lakeScan: 'lake-scan', plugins: 'plugins'
});

const roles = { record: 'records', 'vector-search': 'vectors', 'lake-scan': 'lake', plugins: 'plugins' };
const digest = s => typeof s === 'string' && /^[a-f0-9]{64}$/.test(s);
const positive = s => decimal(s) && s !== '0';
const width = s => positive(s) && decimal(s, true);
const payload = s => typeof s === 'string' && s.length <= 131072 &&
  s.length % 2 === 0 && /^[a-f0-9]+$/.test(s);

function parseGrant(bytes, reference) {
  const lines = bytes.toString('latin1').split('\n');
  check(lines.shift() === 'protocol=' + queryProtocol && typeof reference === 'string' &&
    /^[a-z0-9_-]{1,64}$/.test(reference) && lines.shift() === 'reference=' + reference &&
    lines.pop() === '' && lines.length > 0);
  const target = Object.create(null);
  for (const role of Object.values(roles)) {
    if (!lines[0]?.startsWith(role + '=')) continue;
    const parts = lines.shift().slice(role.length + 1).split(':');
    if (role === 'records') {
      const [fileId, generation, rootBlake3] = parts;
      check(parts.length === 3 && positive(fileId) && positive(generation) && digest(rootBlake3));
      target.records = { fileId, generation, rootBlake3 };
    } else if (role === 'lake') {
      const [version, pin, kind] = parts;
      check(parts.length === 3 && positive(version) && digest(pin) && ['ticks', 'records'].includes(kind));
      target.lake = { version, pin, kind };
    } else {
      check(parts.length === 1 && digest(parts[0]));
      target[role] = parts[0];
    }
  }
  check(lines.length === 0);
  return target;
}

function point(s) {
  if (typeof s !== 'string' || !s.length || s.length > 64 * 42) return false;
  const cells = s.split(',');
  if (cells.length > 64) return false;
  let last = 0n;
  for (const cell of cells) {
    const pair = cell.split('=');
    if (pair.length !== 2 || !positive(pair[0]) || !decimal(pair[1], true) || BigInt(pair[0]) <= last)
      return false;
    last = BigInt(pair[0]);
  }
  return true;
}

// Validate before invoking policy, with no scalar coercion by GraphQL.js.
export function queryVariables(op, v) {
  if (op === 'record') check(positive(v.sequence) && (v.position === '0' || width(v.position)), 'invalid_input');
  if (op === 'vector-search') check(['manhattan', 'euclidean', 'cosine', 'normalized'].includes(v.metric) &&
    decimal(v.exchangeNs, true) && positive(v.knownThrough) && Number.isInteger(v.limit) &&
    v.limit > 0 && v.limit <= 32 && point(v.point), 'invalid_input');
  if (op === 'lake-scan') check(positive(v.first) && positive(v.last) && BigInt(v.first) <= BigInt(v.last) &&
    BigInt(v.last) - BigInt(v.first) < 128n, 'invalid_input');
  return Object.freeze(v);
}

function shape(r, keys) {
  check(r !== null && typeof r === 'object' && !Array.isArray(r) &&
    Object.keys(r).length === keys.length && keys.every(k => Object.hasOwn(r, k)));
}

function record(r, expected, v) {
  shape(r, recordKeys);
  check(r.fileId === expected.fileId && r.generation === expected.generation &&
    r.rootBlake3 === expected.rootBlake3 && r.sequence === v.sequence && r.position === v.position &&
    positive(r.requestId) && positive(r.firstSeq) && positive(r.lastSeq) && positive(r.receiptGeneration) &&
    BigInt(r.firstSeq) <= BigInt(v.sequence) && BigInt(v.sequence) <= BigInt(r.lastSeq) &&
    BigInt(r.receiptGeneration) <= BigInt(r.generation) && digest(r.receiptRootBlake3) &&
    (r.receiptGeneration !== r.generation || r.receiptRootBlake3 === r.rootBlake3));
  if (v.position === '0') {
    check(r.width === '0' && r.state === 'fix' && payload(r.valueHex));
  } else {
    check(width(r.width) && BigInt(v.position) <= BigInt(r.width) &&
      ((r.state === 'null' && r.valueHex === null) ||
       (r.state === 'empty' && r.valueHex === '') ||
       (r.state === 'value' && payload(r.valueHex))));
  }
  // Never coerce a quote to a numeric type or replace invalid UTF-8 with U+FFFD.
  // ignoreBOM preserves a leading BOM in the decoded string.
  let valueText = null;
  if (r.valueHex !== null) {
    try {
      valueText = new TextDecoder('utf-8', { fatal: true, ignoreBOM: true }).decode(Buffer.from(r.valueHex, 'hex'));
    } catch { /* Opaque binary field. valueHex remains authoritative. */ }
  }
  return { ...r, valueText };
}

function validateResult(op, r, target, v) {
  switch (op) {
    case 'capabilities': {
      shape(r, ['operations']);
      check(Array.isArray(r.operations) && r.operations[0] === 'capabilities');
      const available = ['capabilities', ...Object.keys(roles).filter(k => target[roles[k]])];
      let last = -1;
      for (const name of r.operations) {
        const next = available.indexOf(name);
        check(next > last);
        last = next;
      }
      break;
    }
    case 'plugins': {
      shape(r, ['catalogSha256', 'components']);
      check(r.catalogSha256 === target.plugins && Array.isArray(r.components) && r.components.length <= 128);
      const seen = new Set();
      for (const c of r.components) {
        shape(c, ['name', 'revision']);
        check(typeof c.name === 'string' && /^[a-z][a-z0-9_]{0,63}$/.test(c.name) &&
          !seen.has(c.name) && typeof c.revision === 'string' && /^[0-9a-f]{40}$/.test(c.revision));
        seen.add(c.name);
      }
      check(sha(r.components.map(c => c.name + '\t' + c.revision + '\n').join('')) === target.plugins);
      break;
    }
    case 'record': return record(r, target.records, v);
    case 'vector-search':
      shape(r, ['pin', 'hits']);
      check(r.pin === target.vectors && Array.isArray(r.hits) && r.hits.length <= v.limit);
      for (const hit of r.hits) {
        shape(hit, ['first', 'last', 'distance']);
        check(positive(hit.first) && positive(hit.last) && BigInt(hit.first) <= BigInt(hit.last) &&
          BigInt(hit.last) <= BigInt(v.knownThrough) && typeof hit.distance === 'string' &&
          /^(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?$/.test(hit.distance) &&
          Number.isFinite(Number(hit.distance)));
      }
      break;
    case 'lake-scan':
      shape(r, ['version', 'pin', 'kind', 'rows']);
      check(r.version === target.lake.version && r.pin === target.lake.pin && r.kind === target.lake.kind &&
        Array.isArray(r.rows) && BigInt(r.rows.length) === BigInt(v.last) - BigInt(v.first) + 1n);
      for (const [i, row] of r.rows.entries()) {
        shape(row, ['arrival', 'dataHex']);
        check(row.arrival === String(BigInt(v.first) + BigInt(i)) && payload(row.dataHex));
        if (r.kind === 'ticks') {
          const cols = Buffer.from(row.dataHex, 'hex').toString('latin1').split('\t');
          check(cols.length === 4 && positive(cols[0]) && cols.slice(1).every(n => decimal(n, true)));
        }
      }
      break;
    default: check(false, 'unsupported');
  }
  return r;
}

export function bindQuery({ provider, providerSha256, storeFd, reference, manifestSha256, manifest }) {
  check(Buffer.isBuffer(manifest) && manifest.length <= 8192);
  const bytes = Buffer.from(manifest);
  check(sha(bytes) === manifestSha256);
  const target = parseGrant(bytes, reference);
  const pinned = pinnedProvider({ provider, providerSha256, storeFd },
    ['--store-fd', '3', '--manifest-sha256', manifestSha256], true);
  const extension = Object.freeze({ protocol: queryProtocol, reference, manifestSha256, providerSha256 });
  return {
    extension,
    async invoke(operation, v) {
      check(operation === 'capabilities' || Object.hasOwn(roles, operation) && target[roles[operation]],
        'unsupported');
      let args = [];
      if (operation === 'record') args = [v.sequence, v.position];
      if (operation === 'vector-search')
        args = [v.metric, v.exchangeNs, v.knownThrough, String(v.limit), v.point];
      if (operation === 'lake-scan') args = [v.first, v.last];
      const reply = await pinned(launch => native(launch(operation, args, 5000), bytes, true));
      shape(reply, ['protocol', 'reference', 'manifestSha256', 'operation', 'args', 'result']);
      check(reply.protocol === queryProtocol && reply.reference === reference &&
        reply.manifestSha256 === manifestSha256 && reply.operation === operation &&
        Array.isArray(reply.args) && reply.args.length === args.length &&
        reply.args.every((arg, i) => arg === args[i]));
      return validateResult(operation, reply.result, target, v);
    }
  };
}
