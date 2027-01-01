# Wall-panel integration

The panel's `/connect` route is an adapter over this module. It selects
`POST`, supplies each available request-body chunk, and maps a successful
`ConnectParams` to its Wi-Fi/provisioning flow. It maps errors to its local JSON
response contract; the component deliberately does not prescribe HTTP status
or trigger connection, AP transitions, reboot, or storage.

Panel behavior—AP display, recovery, mDNS filtering, Controller population, and
persistence—is therefore independently testable in the panel app. #14 visual
components remain panel-local and are not part of this repository.

The future mDNS/Controller module may share parsed discovery records and
directory semantics, while #13's controller selection, `/hosts` policy, and UI
remain adapters.
