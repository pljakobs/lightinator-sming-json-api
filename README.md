# lightinator-sming-json-api

Small, host-testable JSON/protocol component for Lightinator Sming
applications. The first deep module is the canonical `POST /connect` body shape
and bounded validation; Wi-Fi, access-point, persistence, lighting, and HTTP
response policy remain application-owned.

```cpp
#include <Lightinator/JsonApi/Connect.h>

lightinator::jsonapi::ConnectBodyImporter importer;
importer.write(chunk.data(), chunk.size());
auto result = importer.finish();
if (result.ok()) {
    use(result.params().ssid, result.params().password);
} else {
    report(result.error().code, result.error().message);
}
```

The authoritative ConfigDB schema is
[`schema/connect-api.cfgdb`](schema/connect-api.cfgdb). Build the Sming component
from this directory, or run the portable host tests with `make host-test`.

License: GPL-3.0.

See [the interface contract](docs/interface.md) and the
[firmware](docs/firmware-integration.md) and
[panel](docs/panel-integration.md) integration notes. See
[versioning](docs/versioning.md) before consuming a release.

## Extraction map

The repository name reflects the wire-API starting point and remains
backward-compatible, while future modules stay separate under
`Lightinator/<module>` namespaces:

1. ConfigDB-backed connect schema, bounded import, validation, and typed result.
2. Network transport models shared by firmware and panel.
3. App-independent mDNS discovery records and Controller directory models.
4. Candidate OTA/MQTT transport and state-machine seams, only where firmware
   semantics match.
5. Shared core of API handlers: schema, validation, and semantic dispatch.

Endpoint adapters continue to own Wi-Fi, light control, access point,
persistence, hardware, and callback behavior. Each extraction is independently
versioned and tested; protocol validation is never mixed with device callbacks.
