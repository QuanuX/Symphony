// SPDX-License-Identifier: AGPL-3.0-only
import { readFileSync } from 'node:fs';
import { buildSchema, execute, parse, validate } from 'graphql';
import { bind, check, decimal, Fault, sha } from './provider.js';
import { bindQuery, operations, queryProtocol, querySDL, querySources, queryVariables } from './query.js';

const sdl = readFileSync(new URL('./schema.graphql', import.meta.url), 'utf8');
const schemaSha256 = sha(sdl);
const schema = buildSchema(sdl);
const querySchema = buildSchema(querySDL);
const querySchemaSha256 = sha(querySDL);
const snapshot = '{ stream epoch fileId generation rows firstArrival lastArrival bytes ' +
  'imageSha256 rootBlake3 logicalBlake3 }';
const row = '{ arrivalSeq ingressNs exchangeNs value }';
const sources = {
  inspect: 'query Inspect { inspect ' + snapshot + ' }',
  verify: 'query Verify { verify ' + snapshot + ' }',
  receipt: 'query Receipt($requestId: String!) { receipt(requestId: $requestId) ' +
    '{ requestId generation firstSeq lastSeq rootBlake3 } }',
  asOf: 'query AsOf($exchangeNs: String!, $knownThrough: String!, $maxAgeNs: String) ' +
    '{ asOf(exchangeNs: $exchangeNs, knownThrough: $knownThrough, maxAgeNs: $maxAgeNs) ' + row + ' }',
  scan: 'query Scan($after: String!, $knownThrough: String!, $first: Int!) ' +
    '{ scan(after: $after, knownThrough: $knownThrough, first: $first) { items ' + row + ' hasMore } }'
};

// Build plans once from this package only. Never parse or register request text.
const plans = new Map();
const allSources = { ...sources, ...querySources };
export const documents = Object.freeze(Object.fromEntries(Object.entries(allSources).map(([name, source]) => {
  const companion = Object.hasOwn(operations, name);
  const planSchema = companion ? querySchema : schema;
  const digest = companion ? querySchemaSha256 : schemaSha256;
  const id = sha('hivedb-graphql/1\n' + digest + '\n' + source);
  const document = parse(source);
  check(validate(planSchema, document).length === 0, 'schema');
  const operation = companion ? operations[name] : 'snapshot.' + (name === 'asOf' ? 'as-of' : name);
  const keys = document.definitions[0].variableDefinitions.map(d => d.variable.name.value);
  plans.set(id, { name, operation, document, keys, companion, planSchema, digest });
  return [name, Object.freeze({ id, source })];
})));

function fields(input, names) {
  check(input !== null && typeof input === 'object' &&
    [null, Object.prototype].includes(Object.getPrototypeOf(input)), 'invalid_input');
  const copy = Object.create(null);
  for (const key of Reflect.ownKeys(input)) {
    const descriptor = Object.getOwnPropertyDescriptor(input, key);
    check(names.includes(key) && descriptor.enumerable && 'value' in descriptor, 'invalid_input');
    copy[key] = descriptor.value;
  }
  return copy;
}

function variables(input, keys) {
  const values = fields(input, keys);
  for (const key of keys) {
    if (key === 'maxAgeNs' && !Object.hasOwn(values, key)) continue;
    const v = values[key];
    check(key === 'first' ? Number.isInteger(v) && v >= 1 && v <= 128 :
      decimal(v, key === 'exchangeNs'), 'invalid_input');
  }
  check(values.requestId !== '0' &&
    (values.after === undefined || BigInt(values.after) <= BigInt(values.knownThrough)), 'invalid_input');
  return Object.freeze(values);
}

function argumentsFor(name, args) {
  switch (name) {
    case 'receipt': return { request_id: args.requestId };
    case 'asOf': return { exchange_ns: args.exchangeNs, known_through: args.knownThrough,
      ...(args.maxAgeNs !== undefined ? { max_age_ns: args.maxAgeNs } : {}) };
    case 'scan': return { after: args.after, known_through: args.knownThrough, first: String(args.first) };
    default: return {};
  }
}

function tick(t, known) {
  check(Object.keys(t).length === 4 && decimal(t.arrival_seq) && t.arrival_seq !== '0' &&
    BigInt(t.arrival_seq) <= BigInt(known) && decimal(t.ingress_ns, true) &&
    decimal(t.exchange_ns, true) && decimal(t.value, true));
  return { arrivalSeq: t.arrival_seq, ingressNs: t.ingress_ns, exchangeNs: t.exchange_ns, value: t.value };
}

function project(name, r) {
  if (name === 'receipt') {
    const t = r.receipt;
    if (t === null) return null;
    check(Object.keys(t).length === 5 && t.request_id === r.request_id &&
      decimal(t.generation) && t.generation !== '0' && BigInt(t.generation) <= BigInt(r.generation) &&
      decimal(t.first_seq) && decimal(t.last_seq) && t.first_seq !== '0' &&
      BigInt(t.first_seq) <= BigInt(t.last_seq) && BigInt(t.last_seq) <= BigInt(r.rows) &&
      typeof t.root_blake3 === 'string' && /^[a-f0-9]{64}$/.test(t.root_blake3));
    return { requestId: t.request_id, generation: t.generation,
      firstSeq: t.first_seq, lastSeq: t.last_seq, rootBlake3: t.root_blake3 };
  }
  if (name === 'asOf') {
    check(BigInt(r.known_through) <= BigInt(r.rows));
    if (r.row === null) return null;
    const t = tick(r.row, r.known_through);
    const age = BigInt(r.exchange_ns) - BigInt(t.exchangeNs);
    check(age >= 0n && (r.max_age_ns === undefined || age <= BigInt(r.max_age_ns)));
    return t;
  }
  if (name === 'scan') {
    const remaining = BigInt(r.known_through) - BigInt(r.after);
    check(BigInt(r.known_through) <= BigInt(r.rows) && Array.isArray(r.items) &&
      r.items.length === Math.min(Number(remaining), Number(r.first)) &&
      r.has_more === (remaining > BigInt(r.first)));
    const items = r.items.map((item, i) => {
      const t = tick(item, r.known_through);
      check(BigInt(t.arrivalSeq) === BigInt(r.after) + BigInt(i + 1));
      return t;
    });
    return { items, hasMore: r.has_more };
  }
  return { stream: r.stream, epoch: r.epoch, fileId: r.file_id, generation: r.generation,
    rows: r.rows, firstArrival: r.first_arrival ?? null, lastArrival: r.last_arrival ?? null,
    bytes: r.bytes, imageSha256: r.image_sha256, rootBlake3: r.root_blake3, logicalBlake3: r.logical_blake3 };
}

function error(code) {
  return { errors: [{ message: 'Query rejected', extensions: { code } }] };
}

function binding(config, session = false) {
  try {
    const companion = config.protocol === queryProtocol;
    check((companion && !session) || config.protocol === undefined || config.protocol === 'sdv.hivedb.snapshot/1');
    const provider = companion ? bindQuery(config) : bind(config);
    const authorize = config.authorize;
    check(typeof authorize === 'function');
    return { provider, authorize };
  } catch {
    throw new Fault('binding');
  }
}

export function createQueryService(config) {
  const { provider, authorize } = binding(config);
  return service(provider, authorize).query;
}

export function openAsOfSession(config, principal) {
  return openSession(config, principal, false);
}

export function openFollowingAsOfSession(config, principal) {
  return openSession(config, principal, true);
}

async function grant(authorize, principal, scope) {
  try {
    check(principal != null && await authorize(principal, Object.freeze(scope)) === true);
  } catch {
    throw new Fault('denied');
  }
}

function sessionIdentity(binding, snapshot) {
  return Object.freeze({ ...binding, reference: snapshot.reference, manifestSha256: snapshot.manifest_sha256,
    session: Object.freeze(project('inspect', snapshot)) });
}

async function openSession(config, principal, following) {
  const { provider, authorize } = binding(config, true);
  await grant(authorize, principal, { ...provider.extension, schemaSha256, id: documents.asOf.id,
    operation: following ? 'snapshot.follow' : 'snapshot.session', variables: Object.freeze({}) });
  const session = await provider.openSession(following);
  session.extension = sessionIdentity(provider.extension, session.ready);
  const { query, advance } = service(session, (actor, request) =>
    actor === principal && authorize(actor, request));
  return Object.freeze({ get identity() { return session.extension; }, query, close: session.close,
    ...(following ? { advance } : {}),
    get closed() { return session.closed; } });
}

function service(provider, authorize) {
  let busy = false;
  // Host-only control method. It shares admission with queries through the
  // whole authorization and exchange, including asynchronous policy calls.
  async function advance(next, principal) {
    check(!provider.closed, 'closed');
    check(!busy, 'busy');
    busy = true;
    try {
      const input = fields(next, ['reference', 'manifest', 'manifestSha256']);
      const previous = provider.extension;
      const reply = await provider.advance(input, candidate =>
        grant(authorize, principal, { ...sessionIdentity(previous, candidate), previous,
          schemaSha256, id: documents.asOf.id, operation: 'snapshot.advance', variables: Object.freeze({}) }));
      provider.extension = sessionIdentity(previous, reply);
      return provider.extension;
    } catch (cause) {
      await provider.close();
      throw cause instanceof Fault ? cause : new Fault('provider_failure');
    } finally {
      busy = false;
    }
  }
  async function query(request, principal) {
    if (provider.closed) return error('closed');
    if (busy) return error('busy');
    busy = true;
    try {
      const { id, variables: input } = fields(request, ['id', 'variables']);
      check(typeof id === 'string' && id.length === 64 && plans.has(id), 'unsupported');
      check(!provider.close || id === documents.asOf.id, 'unsupported');
      const { name, operation, document, keys, companion, planSchema, digest } = plans.get(id);
      check(companion === (provider.extension.protocol === queryProtocol), 'unsupported');
      const values = companion ? queryVariables(operation, fields(input, keys)) : variables(input, keys);
      const extensions = Object.freeze({ ...provider.extension, schemaSha256: digest, id, operation });
      await grant(authorize, principal, { ...extensions, variables: values });
      const result = await execute({ schema: planSchema, document, variableValues: values,
        rootValue: { [name]: async args => companion ? provider.invoke(operation, args) :
          project(name, await provider.invoke(operation, argumentsFor(name, args))) } });
      if (result.errors) throw result.errors[0].originalError;
      const response = { data: result.data, extensions };
      // A 64 KiB binary value can require six JSON bytes per scalar in its text
      // projection, in addition to the authoritative hex and receipt.
      check(Buffer.byteLength(JSON.stringify(response)) <= (companion ? 589824 : 32768), 'capacity');
      return response;
    } catch (cause) {
      if (provider.close) await provider.close();
      return error(cause instanceof Fault ? cause.message : 'provider_failure');
    } finally {
      busy = false;
    }
  }
  return { query, advance };
}
