import asyncio, json, websockets

URI = "ws://localhost:18080/ws"

async def recv_until(ws, typ, timeout=2):
    # discards other message types until one of `typ` arrives
    while True:
        m = json.loads(await asyncio.wait_for(ws.recv(), timeout))
        print(f"  got {m}")
        if m["type"] == typ:
            return m["data"]

async def send(ws, **kw):
    await ws.send(json.dumps(kw))

async def move(a, b, cell):
    await send(a, type="playMove", cell=cell)
    return await recv_until(a, "gameState"), await recv_until(b, "gameState")

async def main():
    # 1. X joins, waits
    x = await websockets.connect(URI)
    assert (await recv_until(x, "join"))["mark"] == "X"
    assert (await recv_until(x, "gameState"))["status"] == "waiting"

    # 2. O joins, game starts
    o = await websockets.connect(URI)
    assert (await recv_until(o, "join"))["mark"] == "O"
    assert (await recv_until(x, "gameState"))["status"] == "playing"
    assert (await recv_until(o, "gameState"))["status"] == "playing"

    # 3. third client is rejected and closed, game unaffected
    z = await websockets.connect(URI)
    await asyncio.wait_for(z.wait_closed(), 2)
    assert "No spots left" in z.close_reason, z.close_reason

    # rejected moves
    await send(o, type="playMove", cell=0)          # out of turn
    await recv_until(o, "error")

    sx, so = await move(x, o, 0)
    assert sx["board"][0] == "X" and sx["turn"] == "O"

    await send(o, type="playMove", cell=0)          # occupied
    await recv_until(o, "error")

    # 4. X wins the top row
    await move(o, x, 3)
    await move(x, o, 1)
    await move(o, x, 4)
    sx, so = await move(x, o, 2)
    assert sx["status"] == "won" and sx["winner"] == "X", sx

    # 5. move after end is rejected, restart works
    await send(o, type="playMove", cell=5)
    await recv_until(o, "error")
    await send(x, type="restartGame")
    sx = await recv_until(x, "gameState")
    await recv_until(o, "gameState")
    assert sx["status"] == "playing" and all(c == "" for c in sx["board"]), sx

    # 6. O disconnects mid-game, X goes back to waiting with empty board
    await move(x, o, 0)
    await o.close()
    sx = await recv_until(x, "gameState")
    assert sx["status"] == "waiting" and all(c == "" for c in sx["board"]), sx

    await x.close()
    print("ALL PASS")

asyncio.run(main())