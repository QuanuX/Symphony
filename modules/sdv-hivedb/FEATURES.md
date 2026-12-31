# Symphony Semantic Features

<!-- symphony:ssfv:feature-file:v1:begin -->
```json
{
  "owner_contract": "modules/sdv-hivedb/SPEC.md",
  "protocol": "symphony.ssfv.feature-file.v1",
  "records": [
    {
      "cross_vector_references": [
        {
          "applicability": "applicable",
          "reason": "Record material changes separately.",
          "reference": "knowledge/sclv/SPEC.md",
          "vector": "sclv"
        },
        {
          "applicability": "applicable",
          "reason": "Route source contracts.",
          "reference": "knowledge/skvi/INDEX.md",
          "vector": "skvi"
        },
        {
          "applicability": "applicable",
          "reason": "Publication remains separate.",
          "reference": "knowledge/sodv/SPEC.md",
          "vector": "sodv"
        }
      ],
      "distinctions": [],
      "evidence": [
        "Run the isolated provider, command, persisted document and negative fixture checks in modules/sdv-hivedb/tests/verify.sh."
      ],
      "feature_id": "ssfv:symphony:sdv-hivedb",
      "how": "Bind independently selected executables and immutable manifests to typed read operations.",
      "implementation_languages": [
        {
          "language": "C++",
          "role": "Verify bounded tick snapshots and original record evidence."
        },
        {
          "language": "CMake",
          "role": "Build and stage independently verified native executables."
        },
        {
          "language": "JavaScript",
          "role": "Authorize and validate persisted GraphQL reads."
        }
      ],
      "implementation_paths": [
        "modules/sdv-hivedb/CMakeLists.txt",
        "modules/sdv-hivedb/graphql/index.js",
        "modules/sdv-hivedb/graphql/provider.js",
        "modules/sdv-hivedb/graphql/query.js",
        "modules/sdv-hivedb/providers/query/main.cpp",
        "modules/sdv-hivedb/providers/query/query.cpp",
        "modules/sdv-hivedb/providers/snapshot/src/main.cpp",
        "modules/sdv-hivedb/providers/snapshot/src/verify.cpp"
      ],
      "kind": "feature",
      "non_claims": [
        "No service activation, provider credentials, writer authority or publication."
      ],
      "owner_contract": "modules/sdv-hivedb/SPEC.md",
      "parent_feature_id": "ssfv:symphony:platform",
      "record_version": 2,
      "relationships": [],
      "source_scope": "modules/sdv-hivedb",
      "status": "experimental",
      "title": "SDV HiveDB read provider",
      "what": "Investigate a verified tick capture and its separately pinned record, index and lake views.",
      "when": "Run after the host has authorized a read on a closed dataset.",
      "where": "An independently selected local provider installation.",
      "who": "Operators and authorized agents requesting bounded evidence.",
      "why": "Preserve the original observations and receipt identities across investigations."
    }
  ],
  "source_scope": "modules/sdv-hivedb"
}
```
<!-- symphony:ssfv:feature-file:v1:end -->
