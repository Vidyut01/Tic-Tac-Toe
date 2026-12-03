import { useState } from "react";

type Props = {
  disabled: boolean;
  onCreate: () => void;
  onJoin: (roomId: string) => void;
};

export function Lobby({ disabled, onCreate, onJoin }: Props) {
  const [code, setCode] = useState("");
  const trimmed = code.trim();

  return (
    <div className="flex w-full max-w-sm flex-col gap-6">
      <button
        type="button"
        disabled={disabled}
        onClick={onCreate}
        className="rounded-xl bg-amber-900 px-6 py-4 text-lg font-semibold text-amber-50 shadow-md transition hover:bg-amber-800 disabled:cursor-not-allowed disabled:opacity-50"
      >
        Create a room
      </button>

      <div className="flex items-center gap-3 text-sm font-medium text-amber-950/60">
        <div className="h-px flex-1 bg-amber-950/20" />
        or join a friend
        <div className="h-px flex-1 bg-amber-950/20" />
      </div>

      <form
        className="flex gap-2"
        onSubmit={(e) => {
          e.preventDefault();
          if (trimmed) onJoin(trimmed);
        }}
      >
        <input
          value={code}
          onChange={(e) => setCode(e.target.value)}
          placeholder="Room code"
          aria-label="Room code"
          spellCheck={false}
          autoComplete="off"
          className="min-w-0 flex-1 rounded-xl border-2 border-amber-900/30 bg-amber-50 px-4 py-3 font-mono text-lg tracking-wider text-amber-950 outline-none placeholder:font-sans placeholder:tracking-normal placeholder:text-amber-950/40 focus:border-amber-900"
        />
        <button
          type="submit"
          disabled={disabled || !trimmed}
          className="rounded-xl bg-amber-50 px-5 py-3 font-semibold text-amber-950 shadow-md transition hover:bg-white disabled:cursor-not-allowed disabled:opacity-50"
        >
          Join
        </button>
      </form>
    </div>
  );
}
