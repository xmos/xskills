---
name: xmos-xtcp-integration
description: Use when integrating lib_xtcp or xtcp_if into an XMOS application using Ethernet or Wi-Fi, handling TCP client or server connections, UDP receive events, DNS results, socket IDs, short sends or data buffered at peer close.
---

# Integrating `lib_xtcp`

Use the `lib_xtcp` revision selected by the project. The API names below refer to the socket/event
interface in [`v7.0.1`](https://github.com/xmos/lib_xtcp/blob/v7.0.1/lib_xtcp/api/xtcp.h).
Confirm the network backend and event behavior against the selected revision. For a starting
point, read the TCP and UDP tasks in
[`app_simple_echo`](https://github.com/xmos/lib_xtcp/tree/v7.0.1/examples/app_simple_echo).
Keep `xtcp_if` calls in XC and expose a small boundary to C code if needed; see
[`xmos-c-programming`](../xmos-c-programming/SKILL.md#c-and-xc-interoperability).

## Drive the socket from events

- On `event_ready()`, call `get_event()` to clear the notification and retrieve the event.
  Dispatch by event type first: link events have no socket, and the ID output for
  `XTCP_DNS_RESULT` is a result code.
- Keep the ID returned by `socket()` and use the appropriate ID for each operation. For
  outgoing TCP, check the immediate `connect()` status and wait for `XTCP_NEW_CONNECTION`
  for that socket, with a deadline. On a TCP server, `XTCP_ACCEPTED` identifies the new
  data socket; the listening socket remains separate.
- A successful UDP `connect()` sends no handshake, so do not wait for a TCP-style connect
  event. For an unconnected UDP listener, handle `XTCP_RECV_FROM_DATA` with `recvfrom()`.
  For connected UDP, check the implementation and test the actual event on the pinned backend:
  [`lib_xtcp` issue #73](https://github.com/xmos/lib_xtcp/issues/73) records a case that uses
  `XTCP_RECV_DATA` with `recv()`.
- Respect byte counts and negative errors from send and receive calls. Keep any TCP bytes
  not yet accepted by `send()` pending and handle send and resend notifications according
  to the selected API. TCP receive chunks are not application message boundaries.
- On peer close, preserve data already received into application or wrapper buffers, and
  let consumers read it before reporting end-of-stream. Keep abort, timeout and orderly
  close distinct, and follow the selected API for socket cleanup.

Start with a bounded echo or known-payload test before adding higher layers. Exercise a
second simultaneous socket so success cannot depend on the first socket ID. Check TCP
data immediately followed by peer close, and test connected and unconnected UDP separately
if both are used. Verify on the same backend that the application ships with.
