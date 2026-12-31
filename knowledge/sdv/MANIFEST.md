# Symphony Data Vector Manifest

## Canonical Surfaces

- `knowledge/sdv/INTENT.md`
- `knowledge/sdv/MANIFEST.md`
- `knowledge/sdv/SKILL.md`
- `knowledge/sdv/SPEC.md`
- `knowledge/sdv/ADMISSION.md`

## Relationships

[SDV C++](../../libraries/sdv-cpp/SPEC.md) owns the linked provider and replay contracts. [The HiveDB read module](../../modules/sdv-hivedb/SPEC.md) owns its two executable bindings and the persisted GraphQL adapter. [qxctl](../../tools/qxctl/README.md) owns command syntax and validation. Each provider retains its native commit and verification rules. [Admission](ADMISSION.md) records the limits on composition and evidence.

No component receives permission to select new datasets, install code, expose a listener, place orders or grant mutations by discovery.
