import { useState } from "react";
import type { GameState, Mark } from "../hooks/useGameSocket";
import { Board } from "./Board";

const EMPTY_BOARD: Mark[] = Array(9).fill("");

type Props = {
  roomId: string;
  mark: Mark | null;
  game: GameState | null;
  onPlay: (cell: number) => void;
  onRestart: () => void;
  onLeave: () => void;
};

function statusText(game: GameState | null, mark: Mark | null): string {
  if (!game || game.status === "waiting") return "Waiting for an opponent…";
  if (game.status === "draw") return "It's a draw";
  if (game.status === "won") return game.winner === mark ? "You win!" : "You lose";
  return game.turn === mark ? "Your turn" : "Opponent's turn";
}

export function GameRoom({ roomId, mark, game, onPlay, onRestart, onLeave }: Props) {
  const [copied, setCopied] = useState(false);
  const over = game?.status === "won" || game?.status === "draw";
  const canPlay = game?.status === "playing" && game.turn === mark;

  async function copyCode() {
    try {
      await navigator.clipboard.writeText(roomId);
      setCopied(true);
      setTimeout(() => setCopied(false), 1500);
    } catch {
      // Clipboard is unavailable outside secure contexts; the code is still selectable.
    }
  }

  return (
    <div className="flex flex-col items-center gap-6">
      <div className="flex items-center gap-3 rounded-xl bg-amber-50/70 px-4 py-2 shadow-sm">
        <span className="text-sm text-amber-950/60">Room</span>
        <span className="select-all font-mono text-lg font-semibold tracking-wider text-amber-950">{roomId}</span>
        <button
          type="button"
          onClick={copyCode}
          className="rounded-lg bg-amber-900/10 px-2 py-1 text-sm font-medium text-amber-950 transition hover:bg-amber-900/20"
        >
          {copied ? "Copied" : "Copy"}
        </button>
      </div>

      <div className="text-center">
        <p className="text-3xl font-bold text-amber-950" aria-live="polite">
          {statusText(game, mark)}
        </p>
        {mark && (
          <p className="mt-1 text-amber-950/70">
            You are{" "}
            <span className={`font-black ${mark === "X" ? "text-rose-600" : "text-sky-700"}`}>{mark}</span>
          </p>
        )}
      </div>

      <Board board={game?.board ?? EMPTY_BOARD} myMark={mark} canPlay={canPlay} onPlay={onPlay} />

      <div className="flex gap-3">
        {over && (
          <button
            type="button"
            onClick={onRestart}
            className="rounded-xl bg-amber-900 px-5 py-3 font-semibold text-amber-50 shadow-md transition hover:bg-amber-800"
          >
            Play again
          </button>
        )}
        <button
          type="button"
          onClick={onLeave}
          className="rounded-xl bg-amber-50 px-5 py-3 font-semibold text-amber-950 shadow-md transition hover:bg-white"
        >
          Leave room
        </button>
      </div>
    </div>
  );
}
