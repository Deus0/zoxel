# Networking

Players on a lan see each other in one realm: a host's room, joined from the Multiplayer menu, each player's
position streamed to the others, a body standing in for each. How it works: [engine/networking.md](../engine/networking.md).

Changed from the first plan: players meet in a room (the host's realm, its seed sent on joining) rather than by
matching seeds, and each is a body like a player's (from its character seed, walking as it moves) rather than a cube.

- [x] Register a test for IPv4 address and port conversion.
- [x] Check endpoint formatting with a five digit port.
- [x] Send one datagram between two ephemeral loopback sockets and verify its source.
- [x] Verify a second datagram survives the first queue drain.
- [x] Close a room and verify its UDP port can be rebound.
- [x] Encode a position update with its peer id and tick (`net_transform_packet`), the room versioned on discovery.
- [x] Decode a known position update and check its coordinates (`network_transform_relay`).
- [x] Drop incomplete or unknown messages before updating peer state (`network_packet_filter`, a broken transform).
- [x] Associate a sending endpoint with one peer entity.
- [x] Send local player position updates at a bounded rate (`zox_net_transform_rate`, 10 a second).
- [x] Relay an update to the room's other peers.
- [x] Check that the sender receives no echo.
- [x] Ignore stale position updates.
- [x] Move one body per remote peer (`network_body_follow`, `network_host_game`).
- [x] Remove a peer after updates stop (`zox_net_peer_timeout`), or when it leaves (`network_peer_leave`).
- [x] Reliable packets for joining and peers: acked, resent, repeats dropped (`network_reliable_resend`).
- [x] Find rooms on the lan (`network_discover`), list them in a Multiplayer menu, join one (`network_join_game`).
- [x] Host from the Multiplayer menu's footer, a new realm or continue one; the pause menu shows the room.
- [ ] Fade a peer's body in and out, rather than appearing and vanishing.
- [ ] Join by typing an address (rooms past the lan).
- [ ] A client's toast when the host closes the room or is lost, and back to the main menu.
- [ ] Block edits, npcs and the realm's time shared through the room (a joined realm drifts from the host's now).
- [x] Two game processes in a test (`network_pair`, tst.sh `paired_tests`).
- [x] Share block edits (chunks3/net: players' edits through the room, the host decides, kept and sent to joiners,
      reapplied to chunks made again; `network_voxels`).
- [ ] Share doors opening (block activations on a queue first, todo.md Refactors).
- [ ] A saved realm's edits from before it was hosted: send its edited chunks to clients (their octrees, in pieces).

What's next, towards playing a whole game together: [todo.md, Networking](../todo.md#networking).
