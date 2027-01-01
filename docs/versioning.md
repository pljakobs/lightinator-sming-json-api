# Versioning

Compatibility is semantic within the wire contract:

- Patch: implementation, tests, diagnostics, and documentation fixes that do
  not accept or reject a payload differently.
- Minor: backward-compatible additions, introduced behind a separate module or
  optional field where consumers can continue using the prior contract.
- Major: required-field, type, endpoint, or rejection-rule changes for an
  existing module.

The first consumer-ready baseline is tagged `v0.1.0` after review. Consumers
pin a tag or commit rather than a moving branch. Schema and generated-contract
changes are committed together, and `make host-test` regenerates and verifies
the portable contract.

Future modules use independent public headers and semantic contracts, so
mDNS, Controller directory, OTA, MQTT, or API-handler evolution does not force
the unrelated connect wire contract to move.
