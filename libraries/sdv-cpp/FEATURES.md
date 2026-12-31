# Symphony Semantic Features

<!-- symphony:ssfv:feature-file:v1:begin -->
```json
{
  "owner_contract": "libraries/sdv-cpp/SPEC.md",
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
        "Exercise the independent reference and HiveDB stores, decision cut tests and SBV strategy prefix fixtures."
      ],
      "feature_id": "ssfv:symphony:sdv-cpp",
      "how": "Authorize operations against a pinned descriptor, compare complete ordered inputs and restrict the strategy reader to its visible prefix.",
      "implementation_languages": [
        {
          "language": "C++",
          "role": "Provider sessions, conformance, receipt handling, decision digests and strategy callbacks."
        }
      ],
      "implementation_paths": [
        "libraries/sdv-cpp/replay/include/sdv/replay/cut.hpp",
        "libraries/sdv-cpp/replay/include/sdv/replay/sbv.hpp",
        "libraries/sdv-cpp/replay/include/sdv/replay/sdk.hpp",
        "libraries/sdv-cpp/replay/src/replay.cpp",
        "libraries/sdv-cpp/replay/src/sbv.cpp",
        "libraries/sdv-cpp/sdk/include/sdv/conformance.hpp",
        "libraries/sdv-cpp/sdk/include/sdv/hivedb.hpp",
        "libraries/sdv-cpp/sdk/include/sdv/provider.hpp",
        "libraries/sdv-cpp/sdk/include/sdv/reference.hpp"
      ],
      "kind": "feature",
      "non_claims": [
        "No remote administration, automatic submission, leader election, broker execution or entitlement grant."
      ],
      "owner_contract": "libraries/sdv-cpp/SPEC.md",
      "parent_feature_id": "ssfv:symphony:platform",
      "record_version": 2,
      "relationships": [],
      "source_scope": "libraries/sdv-cpp",
      "status": "experimental",
      "title": "SDV provider and replay libraries",
      "what": "Link authorized provider sessions and compare evidence from bounded multi-source decision views.",
      "when": "When consuming a selected prefix, resolving a pending local request or replaying a strategy decision.",
      "where": "In the linking application, with an optional local record directory.",
      "who": "A host or research application using explicit local bindings.",
      "why": "Preserve original observations and distinguish late arrivals from changes in the decision inputs."
    }
  ],
  "source_scope": "libraries/sdv-cpp"
}
```
<!-- symphony:ssfv:feature-file:v1:end -->
