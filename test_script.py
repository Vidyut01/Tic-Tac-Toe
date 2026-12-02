import asyncio, json, websockets

URI = "ws://localhost:18080/ws"
DEBUG = False

async def recv_until(ws, typ, timeout=2):
    # discards other message types until one of `typ` arrives
    while True:
        m = json.loads(await asyncio.wait_for(ws.recv(), timeout))
        if DEBUG:
            print(f"  got {m}")
        if m["type"] == typ:
            return m.get("data", {})

async def send(ws, **kw):
    await ws.send(json.dumps(kw))

async def expect_error(ws):
    return await recv_until(ws, "error")

async def move(a, b, cell):
    """a plays `cell`; both a and b receive the new state."""
    await send(a, type="playMove", cell=cell)
    return await recv_until(a, "gameState"), await recv_until(b, "gameState")

async def create(ws):
    await send(ws, type="createRoom")
    j = await recv_until(ws, "join")
    st = await recv_until(ws, "gameState")
    return j, st

async def join(ws, room):
    await send(ws, type="joinRoom", roomId=room)
    return await recv_until(ws, "join")

def empty(board):
    return all(c == "" for c in board)

async def main():
    # --- room creation ---
    x = await websockets.connect(URI)
    j, st = await create(x)
    assert j["mark"] == "X" and j["roomId"], j
    assert st["status"] == "waiting", st
    room = j["roomId"]

    # --- a client outside any room ---
    o = await websockets.connect(URI)
    await send(o, type="playMove", cell=0)
    await expect_error(o)                          # not in a room
    await send(o, type="joinRoom", roomId="NOPE")
    await expect_error(o)                          # unknown room
    await send(o, type="joinRoom", roomId=123)
    await expect_error(o)                          # wrong type

    # --- second player joins, game starts ---
    j = await join(o, room)
    assert j["mark"] == "O" and j["roomId"] == room, j
    assert (await recv_until(x, "gameState"))["status"] == "playing"
    assert (await recv_until(o, "gameState"))["status"] == "playing"

    # --- third client: full room is an error, then it makes its own room ---
    z = await websockets.connect(URI)
    await send(z, type="joinRoom", roomId=room)
    await expect_error(z)
    j2, st2 = await create(z)
    assert j2["roomId"] != room and st2["status"] == "waiting"

    # --- rejected moves ---
    await send(o, type="playMove", cell=0)         # out of turn
    await expect_error(o)

    sx, so = await move(x, o, 0)
    assert sx["board"][0] == "X" and sx["turn"] == "O", sx

    await send(o, type="playMove", cell=0)         # occupied
    await expect_error(o)

    # --- X wins the top row ---
    await move(o, x, 3)
    await move(x, o, 1)
    await move(o, x, 4)
    sx, so = await move(x, o, 2)
    assert sx["status"] == "won" and sx["winner"] == "X", sx

    # --- after the end ---
    await send(o, type="playMove", cell=5)
    await expect_error(o)
    await send(x, type="restartGame")
    sx = await recv_until(x, "gameState")
    await recv_until(o, "gameState")
    assert sx["status"] == "playing" and empty(sx["board"]), sx

    # --- restart mid-game is refused ---
    await move(x, o, 0)
    await send(o, type="restartGame")
    await expect_error(o)

    # --- O leaves; X goes back to waiting; O can rejoin ---
    await send(o, type="leaveRoom")
    await recv_until(o, "left")
    sx = await recv_until(x, "gameState")
    assert sx["status"] == "waiting" and empty(sx["board"]), sx
    await send(o, type="leaveRoom")
    await expect_error(o)                          # not in a room anymore

    j = await join(o, room)
    assert j["mark"] == "O", j                     # took the free seat
    assert (await recv_until(x, "gameState"))["status"] == "playing"
    assert (await recv_until(o, "gameState"))["status"] == "playing"

    # --- disconnects: X drops, O is told; last one out deletes the room ---
    await x.close()
    so = await recv_until(o, "gameState")
    assert so["status"] == "waiting" and empty(so["board"]), so
    await o.close()
    await asyncio.sleep(0.3)

    q = await websockets.connect(URI)
    await send(q, type="joinRoom", roomId=room)
    await expect_error(q)                          # room was deleted
    await q.close()

    # --- isolation: z's room never saw any of the traffic above ---
    try:
        await asyncio.wait_for(z.recv(), 0.3)
        raise AssertionError("z received traffic from another room")
    except asyncio.TimeoutError:
        pass
    await z.close()

    print("ALL PASS")

asyncio.run(main())