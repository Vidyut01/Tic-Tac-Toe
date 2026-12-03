import type { Mark } from "../hooks/useGameSocket";

const LINES = [
  [0, 1, 2], [3, 4, 5], [6, 7, 8],
  [0, 3, 6], [1, 4, 7], [2, 5, 8],
  [0, 4, 8], [2, 4, 6],
];

function winningLine(board: Mark[]): number[] {
  return LINES.find(([a, b, c]) => board[a] && board[a] === board[b] && board[a] === board[c]) ?? [];
}

type Props = {
  board: Mark[];
  myMark: Mark | null;
  canPlay: boolean;
  onPlay: (cell: number) => void;
};

export function Board({ board, myMark, canPlay, onPlay }: Props) {
  const line = winningLine(board);

  return (
    <div className="grid grid-cols-3 gap-2 rounded-2xl bg-amber-950/80 p-2 shadow-xl">
      {board.map((cell, i) => {
        const playable = canPlay && cell === "";
        const winning = line.includes(i);
        return (
          <button
            key={i}
            type="button"
            aria-label={`Cell ${i + 1}${cell ? `, ${cell}` : ""}`}
            disabled={!playable}
            onClick={() => onPlay(i)}
            className={[
              "group grid aspect-square w-24 place-items-center rounded-xl text-6xl font-black transition sm:w-28",
              winning ? "bg-amber-300" : "bg-amber-50",
              playable ? "cursor-pointer hover:bg-amber-100" : "cursor-default",
            ].join(" ")}
          >
            {cell ? (
              <span key="mark" className={cell === "X" ? "text-rose-600" : "text-sky-700"}>{cell}</span>
            ) : (
              playable && myMark && (
                <span key="preview" className="text-stone-300 opacity-0 transition group-hover:opacity-100">{myMark}</span>
              )
            )}
          </button>
        );
      })}
    </div>
  );
}
