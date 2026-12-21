---
applyTo:
  - "protobuf/echo/**"
  - "services/**/*Echo*"
  - "services/echo_console/**"
---

## Echo send-request lifecycle

These rules capture the decisions and failure modes found in earlier Echo work (#1143, #1225, #1247, #1349, #1350). Apply them when changing `Echo`, `EchoOnStreams`, an `EchoPolicy`, or any service or proxy that requests sends or can be stopped, such as `FlashEcho`.

Keep this file current: when a change or review settles an Echo rule that the code does not make clear by itself (through its types, asserts or tests), add the rule here in the same change.

### A send request has exactly one owner state

- A `ServiceProxy` has at most one outstanding send request. `ServiceProxy::RequestSend` aborts when a request is already pending.
- A request is pending from `RequestSend` until it is granted (its `onGranted` callback runs) or cancelled. After that it is not pending, even if a partly sent message is still being streamed.
- While pending, the request can be in one of three places: queued in Echo, being the proxy Echo requested a stream for, or deferred by the `EchoPolicy` (for example `EchoPolicySymmetricKey` and `EchoPolicyDiffieHellman` hold requests in `waitingProxies` during key establishment). Code must not assume a pending request has reached Echo's own queues.
- Cancelling a request that is not pending aborts with `CancelRequestSend with no pending request`. A second cancel of the same request is a bug, not a no-op.

### Echo can cancel requests without telling the owner

- `EchoOnStreams::Reset()` cancels every queued and sending request through `ServiceProxy::CancelRequestSend()`. Resetting a secured policy cancels the requests it deferred in the same way. The service that owns the proxy is not notified.
- A service flag such as `busyWithResponse` therefore only means "this service requested a send". It does not prove the request is still pending. Before cancelling during stop or cleanup, ask Echo with `ServiceProxy::IsRequestSendPending()`.
- An owner that reinitializes a link may reset Echo before it stops its services, for example to stop reading stale input right away. Services must tolerate their request having been cancelled by that reset.

### Echo implementations

- `Echo::IsRequestSendPending(proxy)` and `Echo::CancelRequestSend(proxy)` must agree: a request that is reported pending can be cancelled, including one deferred by the policy (consult `EchoPolicy::PendingRequestSend`).
- A new pure virtual on `Echo` must be implemented in every implementation: `EchoOnStreams`, `services::Console`, and `EchoMock`. Downstream decorators must forward it.

### Stop(onDone) contract for services

- When `onDone` is called the service can be destroyed safely (#1143).
- Operations that cannot be cancelled, such as `hal::Flash` read, write and erase, must finish before `onDone` is called.
- Stop leaves no Echo interaction behind: cancel the service's send request if it is still pending, and always call `MethodDone()` for a method that was started, even if its response is never sent (#1349). Without `MethodDone()` Echo cannot process the next method, and destroying a tracing Echo can trip deserializer lifetime asserts in debug builds (#1349, #1350).
- Cleaning up a service's own method and proxy is the service's job. Releasing Echo's readers and queues is Echo's job (`Reset()`). Neither side reaches into the other's state.
- `MethodDone()` can synchronously continue with buffered input (`EchoOnStreams::ServiceDone()` calls `DataReceivedInReader()`), which can start a new method on the same service before `Stop` finishes. When Echo is reset before the service is stopped there is no buffered input left. Otherwise guard against a new method starting during `Stop`.

### Fail fast

- Check unexpected calls at the call site with `really_assert` or `LOG_AND_ABORT` and a descriptive message, so the stack trace points at the wrong caller instead of at a later, unrelated crash (#1225, #1247).

### Tests

- For changes to request, grant, cancel, reset or stop paths, cover each state of a request: queued in Echo, stream requested but not granted, deferred by a policy (`DeferredSendEchoPolicy`), granted and partly sent, and already cancelled by `Reset()` before the owner stops.
- Test Echo queue behaviour against `EchoOnStreams`. Use `EchoMock` only for service-level behaviour, and make the mock return what Echo would report in that state.
- For stop paths, include the order used by owners in practice: Echo reset first, then service stop.
