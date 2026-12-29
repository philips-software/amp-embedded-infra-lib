---
description: "Echo send cancellation and service shutdown. Use when changing or reviewing Echo, its policies, or services and proxies that send through Echo."
applyTo: "protobuf/echo/**, services/**/*Echo*, services/echo_console/**"
---

# Echo send-request lifecycle

All rules in this file are mandatory.

## Cancellation

- Resetting Echo or its policy can cancel a send without notifying the service that requested it. A service's own flag can therefore outlive its request. Check `ServiceProxy::PendingRequestSend()` before cancelling during stop or cleanup.
- When Echo or a policy drops a send request that it holds, for example on reset, cancel it with `ServiceProxy::CancelRequestSend()`. `ServiceProxy::PendingRequestSend()` relies on this; a request dropped any other way stays pending.
- To hold sends back, for example in a test, use an `EchoPolicy` such as `DeferredSendEchoPolicy`. An `Echo` cannot forward send requests to another `Echo`.

## Service shutdown

- `Stop(onDone)` must leave the service safe to destroy at `onDone`. Wait for operations that cannot be cancelled, and call `MethodDone()` for any unfinished Echo method even if the response is suppressed or Echo has already been reset.
- `MethodDone()` can synchronously dispatch buffered input and start another method before `Stop` returns. If the owner has not already reset Echo, guard against new work starting during shutdown.
- For changes to send cancellation during shutdown, exercise reset-before-stop with a real `EchoOnStreams`. A mock cannot verify that reset and stop agree about who owns the request.
