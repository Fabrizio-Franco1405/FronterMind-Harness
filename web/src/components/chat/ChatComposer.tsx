import { useRef } from "react";
import type { Attachment } from "../../types/chat";
import { FmIcon } from "../ui/FmIcon";

interface ChatComposerProps {
  value: string;
  onChange: (value: string) => void;
  attachment: Attachment | null;
  onAttach: (file: Attachment | null) => void;
  onSend: () => void;
  onStop: () => void;
  streaming: boolean;
}

export function ChatComposer({
  value,
  onChange,
  attachment,
  onAttach,
  onSend,
  onStop,
  streaming,
}: ChatComposerProps) {
  const fileInputRef = useRef<HTMLInputElement | null>(null);

  async function handleFileChange(e: React.ChangeEvent<HTMLInputElement>) {
    const file = e.target.files?.[0];
    if (!file) return;
    const text = await file.text();
    onAttach({ name: file.name, content: text, size: file.size });
    e.target.value = "";
  }

  return (
    <div className="border-t border-[var(--fm-border)] bg-[var(--fm-sidebar)]/80 p-3 sm:p-4">
      <div className="mx-auto flex max-w-3xl flex-col gap-2">
        {attachment && (
          <div className="flex w-fit items-center gap-2 rounded-lg border border-[var(--fm-border)] bg-[var(--fm-surface)] px-3 py-1.5 text-xs">
            <FmIcon name="file/file-text" size={16} className="text-[var(--fm-accent)]" />
            <span className="max-w-[200px] truncate font-medium">{attachment.name}</span>
            <span className="text-[11px] text-[var(--fm-text-muted)]">
              ({Math.max(1, Math.round(attachment.size / 1024))} KB)
            </span>
            <button
              onClick={() => onAttach(null)}
              className="ml-1 rounded p-0.5 text-[var(--fm-text-muted)] hover:text-[#f38ba8]"
              title="Quitar archivo"
            >
              <FmIcon name="action/close" size={12} />
            </button>
          </div>
        )}

        <div className="flex items-end gap-2 rounded-xl border border-[var(--fm-border)] bg-[var(--fm-bg)] p-2">
          <input
            ref={fileInputRef}
            type="file"
            accept=".txt,.md,.json,.csv,.ts,.tsx,.js,.py,.cpp,.h,.qml,.html,.css,.log"
            onChange={handleFileChange}
            className="hidden"
          />

          <button
            type="button"
            onClick={() => fileInputRef.current?.click()}
            className="flex h-9 w-9 shrink-0 items-center justify-center rounded-lg text-[var(--fm-text-muted)] hover:bg-[var(--fm-surface)] hover:text-[var(--fm-text)]"
            title="Adjuntar archivo"
          >
            <FmIcon name="misc/attachement" size={16} />
          </button>

          <textarea
            rows={1}
            value={value}
            onChange={(e) => onChange(e.target.value)}
            onKeyDown={(e) => {
              if (e.key === "Enter" && !e.shiftKey) {
                e.preventDefault();
                onSend();
              }
            }}
            placeholder="Escribe un mensaje o adjunta un documento..."
            className="max-h-36 flex-1 resize-none bg-transparent px-1.5 py-1.5 text-sm text-[var(--fm-text)] focus:outline-none"
          />

          {streaming ? (
            <button
              onClick={onStop}
              className="flex h-9 w-9 shrink-0 items-center justify-center rounded-lg bg-[#f38ba8] text-[#11111b] hover:opacity-90"
              title="Detener respuesta"
            >
              <FmIcon name="media/stop" size={16} />
            </button>
          ) : (
            <button
              onClick={onSend}
              disabled={!value.trim() && !attachment}
              className="flex h-9 w-9 shrink-0 items-center justify-center rounded-lg bg-[var(--fm-accent)] text-[#11111b] hover:opacity-90 disabled:opacity-40"
              title="Enviar"
            >
              <FmIcon name="navigation/arrow-up" size={16} />
            </button>
          )}
        </div>
      </div>
    </div>
  );
}
