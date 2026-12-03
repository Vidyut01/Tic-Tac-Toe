import { useEffect } from "react";
import { useGameSocket } from "./hooks/useGameSocket";
import { Lobby } from "./components/Lobby";
import { GameRoom } from "./components/GameRoom";

// Defaults to the page's own host so another device on the network can play too.
const WS_URL = import.meta.env.VITE_WS_URL ?? `ws://${location.hostname}:18080/ws`;

function App() {
  const { status, state, send, clearError, reconnect } = useGameSocket(WS_URL);

  // Errors fade out on their own after a few seconds.
  useEffect(() => {
    if (!state.error) return;
    const t = setTimeout(clearError, 3000);
    return () => clearTimeout(t);
  }, [state.error, clearError]);

  return (
    <div className="flex min-h-screen flex-col items-center px-4 py-10">
      <header className="mb-10 flex w-full max-w-md items-center justify-center">
        <h1 className="text-2xl font-black tracking-tight text-amber-950">Tic-Tac-Toe</h1>
      </header>

      <main className="flex w-full flex-1 flex-col items-center">
        {state.roomId ? (
          <GameRoom
            roomId={state.roomId}
            mark={state.mark}
            game={state.game}
            onPlay={(cell) => send({ type: "playMove", cell })}
            onRestart={() => send({ type: "restartGame" })}
            onLeave={() => send({ type: "leaveRoom" })}
          />
        ) : (
          <Lobby
            disabled={status !== "open"}
            onCreate={() => send({ type: "createRoom" })}
            onJoin={(roomId) => send({ type: "joinRoom", roomId })}
          />
        )}
      </main>

      {state.error && (
        <div
          role="alert"
          className="fixed bottom-6 left-1/2 flex -translate-x-1/2 items-center gap-3 rounded-xl bg-rose-700 px-4 py-3 text-rose-50 shadow-lg"
        >
          {state.error}
          <button type="button" onClick={clearError} aria-label="Dismiss" className="text-rose-200 hover:text-white">
            ✕
          </button>
        </div>
      )}

      {status === "closed" && (
        <div role="alert" className="flex items-center gap-2 rounded-full bg-rose-700 px-3 py-1 text-sm font-medium text-rose-50">
          Couldn't connect to server
          <button type="button" onClick={reconnect} className="underline underline-offset-2 hover:text-white hover:cursor-pointer">
            Retry
          </button>
        </div>
      )}
    </div>
  );
}

export default App;
