# ft_irc — Testing Guide

This guide explains how to manually verify the IRC server using `netcat`, including registration, messaging, channel moderation, error handling, and TCP stream fragmentation.

> **Scope:** These are reproducible test scenarios with expected behavior, not a claim that every test has passed. Run them against your build. The server supports one channel mode change per `MODE` command.

## 1. Build and start the server

From the repository root:

```bash
make
./ircserv 6667 secret
```

Keep this terminal open. You will use two or three additional terminals for clients.

**Requirements:** `c++` with C++98 support, `make`, and `nc` (netcat). For interactive tests, use `nc -C` if your version supports it: IRC commands are terminated by `\r\n` (CRLF). If `-C` is not available, use another IRC-compatible client or the scripted `printf` examples below.

## 2. Connect and register clients

**Terminal 2 — Alice:**

```bash
nc -C 127.0.0.1 6667
```

Type each line and press Enter:

```irc
PASS secret
NICK alice
USER alice 0 * :Alice Example
```

**Terminal 3 — Bob:**

```bash
nc -C 127.0.0.1 6667
```

```irc
PASS secret
NICK bob
USER bob 0 * :Bob Example
```

**Expected:** Both clients register successfully and receive server welcome messages. Keep these connections open for the following tests.

## 3. Basic protocol commands

| Client | Command | Expected behavior |
|---|---|---|
| Alice | `PING :hello` | Server responds with `:ircserv PONG ircserv :hello` |
| Alice | `NICK alice2` | Nickname changes; users sharing channels receive the change |
| Alice | `NICK alice` | Restore nickname for later tests |
| Alice | `CAP LS` | Server replies with an empty capability list |
| Alice | `UNKNOWNCOMMAND` | Numeric error `421` (unknown command) |

## 4. Channels and messaging

**Alice:**

```irc
JOIN #general
```

**Bob:**

```irc
JOIN #general
```

**Alice:**

```irc
PRIVMSG #general :Hello everyone!
PRIVMSG bob :Private hello!
```

**Expected:** Bob receives both messages. The private message is addressed to Bob only. Alice, as the first member of the new channel, becomes its operator.

**Bob:**

```irc
PART #general :See you later
JOIN #general
```

**Expected:** Bob leaves and rejoins the channel; other members receive the corresponding notifications.

## 5. Topic and channel operator commands

Unless otherwise indicated, run these commands **as Alice**, the original operator of `#general`.

### Topic

```irc
TOPIC #general :Welcome to the channel
TOPIC #general
```

**Expected:** Topic is updated and can be retrieved.

### Invite-only (`+i`)

```irc
MODE #general +i
```

Connect a third registered user, **Charlie**, and try:

```irc
JOIN #general
```

**Expected:** Charlie cannot join (numeric `473`). Then Alice sends:

```irc
INVITE charlie #general
```

Charlie retries:

```irc
JOIN #general
```

**Expected:** Charlie joins successfully. Restore the normal setting:

```irc
MODE #general -i
```

### Channel key (`+k`)

```irc
MODE #general +k mypassword
```

A newly registered client joining with `JOIN #general` should be rejected (numeric `475`); joining with `JOIN #general mypassword` should work if other restrictions allow it.

```irc
MODE #general -k
```

### Operator privileges (`+o`)

```irc
MODE #general +o bob
MODE #general -o bob
```

**Expected:** Bob receives, then loses, channel operator privileges. Try a privileged operation as Bob after removal; it should be rejected (numeric `482`).

### User limit (`+l`)

For a predictable test, use a *fresh channel* with only Alice and Bob:

```irc
JOIN #limited
MODE #limited +l 2
```

Have Bob join `#limited` and then Charlie try to join. **Expected:** Charlie is rejected when the channel is full (numeric `471`). Restore:

```irc
MODE #limited -l
```

### Restricted topic (`+t`)

```irc
MODE #general +t
```

As a non-operator, Bob tries:

```irc
TOPIC #general :Unauthorized topic
```

**Expected:** Server rejects the change (numeric `482`). Alice can change the topic. Restore:

```irc
MODE #general -t
```

### Kick

As Alice:

```irc
KICK #general bob :Removed by operator
```

**Expected:** Bob is removed and channel members receive a KICK notification.

### Mode query and syntax

```irc
MODE #general
MODE #general +it
```

**Expected:** First command reports channel modes; second is rejected because this implementation processes **one mode at a time** (numeric `472`).

## 6. Registration and error handling

Use **fresh connections** when checking registration errors.

| Test | Commands / action | Expected behavior |
|---|---|---|
| Wrong password | `PASS wrongpassword` | Numeric `464`, cannot successfully register without a valid password |
| Duplicate nickname | `PASS secret`, then `NICK alice` while Alice is connected | Numeric `433` |
| Invalid nickname | `NICK bad!nick` | Numeric `432` |
| Missing nickname | `NICK` | Numeric `431` |
| Unregistered command | `JOIN #general` before registration | Numeric `451` |
| Missing PING parameter | `PING` after registration | Numeric `409` |
| Missing MODE parameter | `MODE` after registration | Numeric `461` |
| Unknown channel | `TOPIC #doesnotexist` | Error response rather than a crash |
| Clean quit | `QUIT :Goodbye` | Client is disconnected and resources are released |

Check that the server keeps running and can still serve other clients after these cases.

## 7. TCP fragmentation and buffering

These commands **send CRLF explicitly**, and therefore do not depend on interactive `nc -C`. Run them in a new terminal while the server is listening.

### Split one IRC command across multiple writes

```bash
{ printf 'PASS sec'; sleep 1; printf 'ret\r\nNICK fragment\r\nUSER fragment 0 * :Fragment Test\r\n'; sleep 2; } | nc 127.0.0.1 6667
```

**Expected:** The server buffers the incomplete `PASS` line, reconstructs the command, and registers the client once the remaining bytes arrive.

### Send several commands in one write

```bash
{ printf 'PASS secret\r\nNICK batch\r\nUSER batch 0 * :Batch Test\r\nPING :check\r\n'; sleep 2; } | nc 127.0.0.1 6667
```

**Expected:** All complete commands are parsed in order; a `PONG` containing `check` is returned. Netcat may close early on some platforms; use a longer sleep if needed.

## 8. Stability and memory checks

With Valgrind installed, run:

```bash
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./ircserv 6667 secret
```

While it is running, check:

- Multiple clients connecting and disconnecting in different orders
- Repeated `JOIN` / `PART` and `NICK` changes
- Invalid commands and missing parameters
- Unexpected client termination (close a `nc` terminal)
- Channel creation and removal
- No invalid reads/writes or double-free errors

Stop the server cleanly when finished and review Valgrind output. A process interrupted by a signal may show different shutdown diagnostics, so interpret the report accordingly.

## Test checklist

- [ ] Compile with `make` and start `ircserv`
- [ ] Authenticate two clients
- [ ] Verify PING/PONG and nickname changes
- [ ] Exchange channel and private messages
- [ ] Test JOIN, PART, TOPIC, INVITE, KICK
- [ ] Test modes `+/-i`, `+/-t`, `+/-k`, `+/-o`, `+/-l`
- [ ] Check rejected commands and registration errors
- [ ] Verify fragmented and batched TCP input
- [ ] Check concurrent connections and memory safety

---

These tests document **expected behavior**, based on the project implementation. They are not an exhaustive substitute for the official 42 evaluation.
