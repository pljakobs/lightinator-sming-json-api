# Shared interface contract

`schema/connect-api.cfgdb` is authoritative. The generated contract constants are
derived by `tools/generate_contract.py`; consumers must not fork the shape.

## `ConnectBodyImporter`

- Feeds arbitrary request-body chunks without requiring a contiguous framework
  body.
- Defaults to the schema's 512-byte bound and also permits an explicitly smaller
  integration bound.
- `write` returns false and `finish` reports `body_too_large` immediately after
  an attempted overflow.
- `reset` permits reuse for another request without retaining a password.

`finish` returns `ConnectResult`: `ok()` and typed `params()` for success, or a
stable `ConnectErrorCode`, message, and byte offset for rejection. The parser
accepts only the ConfigDB `connectParams` shape and rejects duplicate and unknown
properties, wrong types, empty SSID, malformed JSON, trailing bytes, and
oversized bodies.

No Wi-Fi, AP, persistence, HTTP status, mDNS, or application callback is owned
here. The application interprets `ConnectParams` and the typed error.

## Module boundaries

- `Lightinator/JsonApi`: schema, bounded import, validation, typed protocol
  results.
- Future `Lightinator/Network`: transport-neutral network models.
- Future `Lightinator/Discovery`: mDNS records and Controller directory models.
- Future `Lightinator/Ota` and `Lightinator/Mqtt`: protocol/state semantics only.
- Future `Lightinator/Api`: common parsing, validation, and semantic dispatch.

Those are candidates, not implemented promises. Extractions proceed only after
shared semantics and host tests are demonstrated. Existing applications remain
adapters for side effects and hardware behavior.
