# WebSocket Tic-Tac-Toe

Multiplayer Tic-Tac-Toe played over WebSockets. The game server is written in C++20 with [Crow](https://github.com/CrowCpp/Crow). Players create or join rooms, and the server runs many games at once, one per room.

```text
.
├── server/   C++ game server (Crow + nlohmann/json)
└── client/   React + TypeScript web client (Vite)
```

## Server

### Requirements

- A C++20 compiler (GCC 13+, Clang 17+ or MSVC 19.29+)
- [CMake](https://cmake.org/download/) 3.20+. On Windows, tick "Add CMake to system PATH" during installation.

Crow and nlohmann/json come as single headers in `server/include/`, so you don't need to install them.

### Build and run

```bash
cd server
cmake -B build
cmake --build build
./build/ttt_server
```

The server listens on port **18080** and accepts WebSocket connections at `ws://localhost:18080/ws`.

### Testing

`server/test_script.py` runs an end-to-end test against a running server. It covers room creation and joining, rejected moves, a win, restarts, leaving and rejoining, disconnects, and isolation between rooms.

```bash
pip install websockets
python server/test_script.py
```

## Client

`client/` contains a React 19 + TypeScript app built with Vite, with the React Compiler and Tailwind CSS. You can create a room, share its code, join a friend's room, play, restart a finished game and leave.

```bash
cd client
npm install
npm run dev
```

Start the server first, then open two browser tabs at the Vite URL to play against yourself. The client connects to `ws://<page host>:18080/ws`, so other devices on your network can join through your machine's IP. To use a different server, set `VITE_WS_URL` (for example `VITE_WS_URL=ws://example.com:18080/ws npm run dev`).

## Protocol

Clients and the server exchange JSON text frames.

### Client → server

Every message has a `type` field.

| `type` | Extra fields | Effect |
| --- | --- | --- |
| `createRoom` | none | Creates a room and seats you as `X`. |
| `joinRoom` | `roomId` (string) | Joins an existing room in the free seat. |
| `playMove` | `cell` (int, 0–8) | Places your mark. Cells are numbered left to right, top to bottom. |
| `restartGame` | none | Starts a new game in the same room. Only allowed once a game is won or drawn. |
| `leaveRoom` | none | Leaves your current room. |

```json
{ "type": "joinRoom", "roomId": "aB3dE9xZ" }
{ "type": "playMove", "cell": 4 }
```

### Server → client

Every message has the form `{ "type": ..., "data": { ... } }`.

| `type` | `data` | Sent when |
| --- | --- | --- |
| `join` | `mark` (`"X"`/`"O"`), `roomId` | You created or joined a room. |
| `gameState` | `status`, `turn`, `winner`, `board` | The game changes. Both players receive it. |
| `left` | `{}` | You left a room. |
| `error` | `message` | A request was rejected (not your turn, room full, cell occupied, …). |

A `gameState` looks like this:

```json
{
  "type": "gameState",
  "data": {
    "status": "playing",
    "turn": "O",
    "winner": "",
    "board": ["X", "", "", "", "", "", "", "", ""]
  }
}
```

- `status` is one of `waiting`, `playing`, `won` or `draw`.
- `board` has 9 entries, each `"X"`, `"O"` or `""` (empty).
- `winner` is `""` unless `status` is `won`.

### Room lifecycle

- A room starts in `waiting` with one player. The game starts when a second player joins.
- If a player leaves or disconnects, the board resets and the other player is put back in `waiting`. The next player to join takes the free seat.
- When the last player leaves, the room is deleted.
- Room IDs are random 8-character alphanumeric strings.

## Credits

- [Crow](https://github.com/CrowCpp/Crow): A C++ micro web framework.
- [nlohmann/json](https://github.com/nlohmann/json): A C++ JSON library.
