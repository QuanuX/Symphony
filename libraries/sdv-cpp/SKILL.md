# Evaluate an SDV provider

Use the [SDK quick start](sdk/README.md) and run the reference test before evaluating a backend. Run destructive conformance probes only against a new dedicated scratch store. Use a read fixture with independent expected bytes for existing data.

To reproduce a decision, authenticate every source and retain the ordered request list, coverage assertion, digest and exact strategy inputs. Run the [late quote example](replay/README.md). A failed integrity check, source gap or unresolved mutation blocks the corresponding operation. Never silently replace it with an empty value or a retry.
