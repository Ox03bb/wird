# Local IPC protocol

The daemon and clients exchange UTF-8 NDJSON over `QLocalSocket`/`QLocalServer`.
Each request has an `id` and `type`; each response echoes the id and contains
`ok` and the current `revision`, plus `result` or `error`. `hello` with the
per-run token is required before any other request. Snapshots contain Quran
metadata but no Quran text; `getAyah` retrieves text on demand.

On Unix, the daemon stores its socket beneath an owner-only runtime directory
and restricts the socket and `runtime.json` to the current user. On Windows it
sets `QLocalServer::UserAccessOption` before listening so the named pipe is
restricted to the current user. These permissions are defense in depth; this
is a same-user local protocol, not a boundary between processes of one user.

The daemon increments its revision only after a successful mutation that
changes observable or persisted state. Reads, rejected requests, and idempotent
setters do not increment it. Every state-changing command emits exactly one
`stateChanged` event at the new revision. Its payload contains the new `state`,
backward-compatible `details`, and a `changes` array of typed `{name, payload}`
entries (for example `positionChanged`, `goalChanged`, `surahCompleted`, or
`goalReached`). A client applies only the next revision; on a gap or reconnect
it requests a full `getState` snapshot.

`reminderDue` is an asynchronous, non-mutating event at the current revision.
The daemon sends the sole OS notification; connected frontends may show
in-app feedback, but must not send another OS notification.
