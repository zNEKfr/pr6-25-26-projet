# Paroles — IPv6 client/server group messaging in C

Team project for the **Network Programming** course (PR6), Bachelor's in Computer Science (L3), Université Paris Cité, 2025–2026.

**Paroles** is a client/server protocol for group discussions. Users register with a server, create groups, invite other users, and post messages (and replies) on each group's thread. The server pushes real-time notifications to group members over **IPv6 multicast** and to individual users over **UDP**.

## Features

- **Registration**: the server assigns each user a unique ID and a UDP port for notifications.
- **Groups**: create a group (the creator becomes its admin), invite users, accept or decline invitations, leave a group. When the admin leaves, the group is closed.
- **Messaging**: post messages on a group's thread, reply to a message, and fetch every message and reply posted since a given point, in the order the server received them.
- **Notifications**:
  - multicast to all group members (new message, member joined, member left, group closed);
  - unicast UDP to a single user (new invitation, one of your messages was read).
- **Error handling**: the server rejects unknown users, malformed requests, and requests about groups the user does not belong to (error code 31).

## Technical highlights

- Written in **C**, using the POSIX sockets API, **IPv6 only** (`AF_INET6`).
- **Binary protocol**: hand-encoded headers in network byte order (big-endian), with a 5-bit request code and an 11-bit ID packed into 16 bits.
- **Concurrent server**: one thread per client connection (`pthread`), with shared state protected by a mutex.
- **Three transport channels**: TCP for requests, UDP for notifications to one user, and IPv6 multicast (`IPV6_JOIN_GROUP`) for group notifications.

## Project structure

```
.
├── Makefile
├── protocole.c / protocole.h   # Message formats and shared helpers (client + server)
├── Serveur/
│   ├── serveur.c               # TCP server, one thread per client, notifications
│   ├── Groupe.c                # Groups, members and invitations
│   └── historique.c            # Message thread and history of each group
└── Client/
    └── client.c                # Interactive client and notification listener
```

## Build and run

Requirements: `gcc`, `make` and a POSIX system (Linux or macOS) with IPv6 enabled.

```bash
make            # builds ./serveur and ./client
./serveur       # listens on port 7777 (IPv6)
./client        # in another terminal, connects to [::1]:7777
```

Start several clients in separate terminals to simulate several users. `make clean` removes the binaries.

## Status

- Implemented: the full protocol over TCP, UDP and multicast.
- Not implemented: the security layer described in the specification (TLS with OpenSSL and Ed25519 request signatures).

## Team

Team project by three students: Nadia Ayachi, Melissa Boukais and Kenz Bounzou.
Original repository hosted on the university's GitLab.
