# Symphony Data Vector for C++

Start with the [late quote example](replay/README.md) or [build a provider](sdk/README.md). Both components work without a running service.

| Component | Use it for |
| --- | --- |
| [Provider SDK](sdk/) | Bind a dataset, test a provider and reconcile a local write whose acknowledgement was lost. |
| [Replay](replay/) | Verify the view available at decision time, bind its inputs and find the first difference between two decisions. |
| [Installed SBV](replay/tests/launch/) | Run a verified historical dataset through a backtest after loss of the primary read path. |
| [Strategy test](replay/tests/sbv.cpp) | Pass original market-by-order bytes from a local capture into the SBV strategy ABI. |

See the [contract](SPEC.md) for source coverage, authorization and recovery. The separately installed [HiveDB commands and GraphQL adapter](../../modules/sdv-hivedb/) are read-only.
