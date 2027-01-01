# Firmware integration

Add this component beside ConfigDB, include its `.cfgdb` schema in ConfigDB
generation, and feed `HttpRequest::getBodyStream()` chunks into
`ConnectBodyImporter`. If no stream is available, import the bounded buffered
body.

On a valid result, the firmware endpoint adapter calls its existing network
manager and persistence policy. On a typed error, the firmware chooses its
HTTP/API error representation. Passwords must not be logged or included in
protocol errors.

The component does not call Wi-Fi, save configuration, start an AP, or reboot.
Controller-specific `/connect` status behavior and authorization remain
firmware-owned.

Future extraction order is connect protocol; reusable networking transport
models; mDNS/Controller directory; OTA/MQTT state and transport; then common API
handler semantics. Any endpoint with distinct hardware or persistence behavior
keeps an application adapter.
