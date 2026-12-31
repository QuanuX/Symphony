# SDV C++ provider and replay profile 1

## Provider session

The host binds one dataset and principal per session and serializes provider access. Authenticate the provider and re-evaluate the policy for each operation. Reject descriptor drift, unsupported versions, invalid IDs and unsupported operations. The descriptor distinguishes volatile and local commit behavior. The [public header](sdk/include/sdv/provider.hpp) defines limits, operation flags, inputs, errors and receipts.

A read selects one request at a specific head. Preserve both timestamps and opaque bytes, including missing and present-empty values. The [reference provider](sdk/include/sdv/reference.hpp) is volatile. The [HiveDB adapter](sdk/include/sdv/hivedb.hpp) requires a host-controlled, stable, pre-created D02 directory dedicated to singleton timestamped wide records. Do not mix arbitrary record batches into this profile.

A host intending to survive restart must retain the exact outstanding request under the correct provider and dataset identity before entering append. Preserve ID, parent, timestamps and bytes. Acknowledgement loss can leave a committed write. Reconcile under separate authorization. Recovery requires authority to reconcile and recover, checks the exact pending intent, and releases the block only on a definitive outcome. Preserve ambiguous state across restart. Never resubmit automatically. A local record receipt says nothing about replication, remote consumers or exchange delivery.

## Replay

Use [cut.hpp](replay/include/sdv/replay/cut.hpp) for ordered sources, time bounds and decisions. Require externally established coverage and authenticated evidence for every admitted prefix. The cut binds exact receipt history before exposing only event-time eligible rows. The [encoding](replay/README.md#digest-encoding) distinguishes missing values, byte strings, signed clocks and source order. Retain the original digest independently of replay. The host owns archive retention, authentication and access rights.

The comparison returns the first structural difference in declared order. It cannot assign a global causal order across unrelated feeds. The optional [SDK adapter](replay/include/sdv/replay/sdk.hpp) loads the specified requests under a pinned head. The [SBV bridge](replay/include/sdv/replay/sbv.hpp) presents one complete prefix of native market-by-order records to a synchronous strategy visitor. The borrowed reader expires with the callback. SBV retains experiment, dataset and outcome semantics.

## Qualifications

Test the [provider contract](sdk/include/sdv/conformance.hpp) and use [replay tests](replay/tests/) to check invalid coverage, changed evidence, permissions, delayed events and native callback boundaries. The host may use the C++ API independently of the read-only CLI. These linked interfaces are experimental and do not grant administrator or service access.

## Optional read failover

A [closed HiveDB pair](sdk/README.md) binds two host-controlled local directories to one authenticated dataset, stream, epoch, file and complete head receipt. Require primary authorization on each read and a separate policy for standby. Only an absent primary directory before a read allows selection of standby. Verify the selected manifest and all referenced records before exposing any row. A miss, denial, malformed source or stale receipt cannot justify trying a different copy. Switching is one-way until explicit host reselection. Keep admitted images immutable and the parent directories under trusted host control throughout the session.

The [installed execution check](replay/tests/launch/) exercises that switch before an SBV run and binds the exact input digest to the result. It uses closed local copies. No writer promotion, replica election or automatic job restart is available through this interface.
