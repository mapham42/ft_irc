*This project has been created as part of the 42 curriculum by mferaoun, mapham and cboma-ya.*

# ft_irc

## Description

`ft_irc` is a C++98 implementation of an IRC server.

The server accepts multiple TCP/IP clients simultaneously and allows them to authenticate, register a nickname and username, join channels, exchange private messages, and use channel operator commands.

All socket operations are handled through a single `poll()`-based event loop. The sockets are configured in non-blocking mode, incoming commands are buffered until a complete `\r\n`-terminated IRC command is received, and outgoing messages are stored in a per-client output buffer until the socket is ready for writing.

The project implements the mandatory channel modes:

- `i`: enable or disable invite-only mode;
- `t`: restrict topic changes to channel operators;
- `k`: set or remove a channel key;
- `o`: give or remove channel operator privileges;
- `l`: set or remove the channel user limit.

## Instructions

### Compilation

Compile the project with:

```bash
make
```

This creates the `ircserv` executable with `-Wall -Wextra -Werror -std=c++98`.

### Execution

Launch the server with:

```bash
./ircserv <port> <password>
```

Example:

```bash
./ircserv 6667 secret
```

The server listens on all network interfaces on the given port. Every client must send the correct password with `PASS` before registering.

The port must be a number between `1` and `65535`.

### Connection with nc

Connect a client with (as in subejct):

```bash
nc -C 127.0.0.1 6667
```

On systems where the `-C` option is unavailable:

```bash
nc 127.0.0.1 6667
```

Register the client with:

```text
PASS secret
NICK alice
USER alice 0 * :Alice Example
```

Then join a channel and send a message:

```text
JOIN #general
PRIVMSG #general :Hello everyone
```

A second client can connect with another nickname and join the same channel to receive the message.

### Reference IRC client

The reference IRC client used for this project is **[insert the name of your reference client here]**.

To connect it to the server, use:

```text
Address: 127.0.0.1
Port: 6667
Password: secret
```

## Supported commands

### Registration and compatibility

- `PASS`
- `NICK`
- `USER`
- `CAP`
- `PING`

### Channels and messaging

- `JOIN`
- `PART`
- `PRIVMSG`
- `QUIT`

### Channel operator commands

- `KICK`
- `INVITE`
- `TOPIC`
- `MODE`

Supported channel modes:

```text
+i / -i
+t / -t
+k / -k
+o / -o
+l / -l
```

This implementation processes one channel mode per `MODE` command.

Examples:

```text
MODE #general +i
MODE #general +k password
MODE #general +o alice
MODE #general +l 5
```
## Resources

- RFC 1459 — Internet Relay Chat Protocol
- RFC 2812 — Internet Relay Chat: Client Protocol
- `poll(2)` manual page
- `socket(2)` manual page
- `fcntl(2)` manual page
- 42 `ft_irc` subject

## AI usage

AI was used to scaffold the initial project structure, implement the server event loop, and draft this README. All generated code was reviewed, compiled, and tested locally. The implementation follows the subject constraints: one `poll()`, non-blocking sockets, and the mandatory IRC commands. The final implementation, technical decisions, and project behaviour remain the responsibility of the authors.

## Testing

For detailed test scenarios, IRC commands,
expected results, and memory checks,
see the [Testing Guide](./TESTING.md).
