import { useCallback, useEffect, useReducer, useRef, useState } from "react";

export type Mark = "X" | "O" | "";
export type GameState = {
  board: Mark[];
  turn: Mark;
  status: "waiting" | "playing" | "won" | "draw";
  winner: Mark;
};

// Server -> client (envelope: { type, data })
type ServerMsg =
  | { type: "join"; data: { mark: Mark; roomId: string } }
  | { type: "gameState"; data: GameState }
  | { type: "left"; data: Record<string, never> }
  | { type: "info"; data: { message: string } }
  | { type: "error"; data: { message: string } };

// Client-only actions
type LocalAction = { type: "clearError" } | { type: "reset" };

// Client -> server (fields at top level, as your server reads them)
export type ClientMsg =
  | { type: "createRoom" }
  | { type: "joinRoom"; roomId: string }
  | { type: "playMove"; cell: number }
  | { type: "restartGame" }
  | { type: "leaveRoom" };

export type ConnectionStatus = "connecting" | "open" | "closed";

export type State = {
  roomId: string | null;
  mark: Mark | null;
  game: GameState | null;
  error: string | null;
};
const initial: State = { roomId: null, mark: null, game: null, error: null };

function reducer(s: State, m: ServerMsg | LocalAction): State {
  switch (m.type) {
    case "join":       return { ...s, roomId: m.data.roomId, mark: m.data.mark, error: null };
    case "gameState":  return { ...s, game: m.data };
    case "left":       return initial;
    case "error":      return { ...s, error: m.data.message };
    case "clearError": return { ...s, error: null };
    // The server drops us from our room when the socket closes.
    case "reset":      return initial;
    default:           return s;   // info: ignored for now
  }
}

export function useGameSocket(url: string) {
  const socketRef = useRef<WebSocket | null>(null);
  const [status, setStatus] = useState<ConnectionStatus>("connecting");
  const [state, dispatch] = useReducer(reducer, initial);
  // Bumping this re-runs the effect, which opens a fresh socket.
  const [attempt, setAttempt] = useState(0);

  useEffect(() => {
    const ws = new WebSocket(url);
    socketRef.current = ws;

    // The `=== ws` guards ignore events from a stale socket
    // (StrictMode's first mount closes its socket after the second one opens).
    ws.onopen    = () => { if (socketRef.current === ws) setStatus("open"); };
    ws.onclose   = () => {
      if (socketRef.current !== ws) return;
      setStatus("closed");
      dispatch({ type: "reset" });
    };
    ws.onmessage = (e) => {
      if (socketRef.current === ws) dispatch(JSON.parse(e.data) as ServerMsg);
    };

    return () => {
      socketRef.current = null;
      ws.close();
    };
  }, [url, attempt]);

  const send = useCallback((msg: ClientMsg) => {
    const ws = socketRef.current;
    if (ws && ws.readyState === WebSocket.OPEN) ws.send(JSON.stringify(msg));
  }, []);

  const clearError = useCallback(() => dispatch({ type: "clearError" }), []);

  const reconnect = useCallback(() => {
    setStatus("connecting");
    setAttempt((n) => n + 1);
  }, []);

  return { status, state, send, clearError, reconnect };
}
