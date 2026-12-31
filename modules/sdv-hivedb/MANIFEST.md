# SDV HiveDB provider manifest

## Canonical Surfaces

- `modules/sdv-hivedb/FEATURES.md`
- `modules/sdv-hivedb/INSTALL.md`
- `modules/sdv-hivedb/INTENT.md`
- `modules/sdv-hivedb/MANIFEST.md`
- `modules/sdv-hivedb/SKILL.md`
- `modules/sdv-hivedb/SPEC.md`
- `modules/sdv-hivedb/providers/snapshot/SPEC.md`
- `modules/sdv-hivedb/providers/query/PROTOCOL.md`
- `modules/sdv-hivedb/graphql/README.md`

## Provider selection

The module stages separately authenticated POSIX executables under libexec. The tick reader is required. The query companion is optional. The host supplies each executable digest, dependencies, reader fingerprint where applicable, directory descriptors and independently authenticated input. This package starts no services.
