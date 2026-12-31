# SDV C++ manifest

## Canonical Surfaces

- `libraries/sdv-cpp/FEATURES.md`
- `libraries/sdv-cpp/INTENT.md`
- `libraries/sdv-cpp/MANIFEST.md`
- `libraries/sdv-cpp/SKILL.md`
- `libraries/sdv-cpp/SPEC.md`

## Composition

The [SDV owner](../../knowledge/sdv/SPEC.md) delegates these runtime-only C++ interfaces. The [provider SDK](sdk/) and [replay core](replay/) version independently at 0.1.0. The host selects the SDK header, a trusted provider, a full local HiveDB library if needed, and a replay build with the desired optional adapters. Select the SBV source adapter only with the checked header and fixture. These libraries have no administrative daemon, remote endpoint or implicit qxctl installation.
