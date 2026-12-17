import type { InferenceParams } from "../../types/chat";
import { FmIcon } from "../ui/FmIcon";

interface InspectorPanelProps {
  open: boolean;
  onClose: () => void;
  params: InferenceParams;
  onChange: (next: InferenceParams) => void;
}

const CTX_PRESETS = [
  { label: "8K", value: 8192 },
  { label: "32K", value: 32768 },
  { label: "128K", value: 131072 },
  { label: "1M", value: 1000000 },
];

export function InspectorPanel({ open, onClose, params, onChange }: InspectorPanelProps) {
  if (!open) return null;

  return (
    <>
      <div onClick={onClose} className="fixed inset-0 z-30 bg-black/60 backdrop-blur-xs lg:hidden" />

      <aside className="fixed inset-y-0 right-0 z-40 flex w-80 shrink-0 flex-col overflow-y-auto border-l border-[var(--fm-border)] bg-[var(--fm-sidebar)] p-4 lg:static">
        <div className="mb-5 flex items-center justify-between">
          <div className="flex items-center gap-2">
            <FmIcon name="navigation/sliders-horizontal" size={16} className="text-[var(--fm-accent)]" />
            <h2 className="text-xs font-semibold uppercase tracking-wider">Parámetros del chat</h2>
          </div>
          <button
            onClick={onClose}
            className="rounded-md p-1 text-[var(--fm-text-muted)] hover:bg-[var(--fm-surface)]"
            aria-label="Cerrar panel"
          >
            <FmIcon name="action/close" size={16} />
          </button>
        </div>

        <div className="flex flex-col gap-5">
          <div>
            <span className="mb-2 block text-xs text-[var(--fm-text-muted)]">Perfil rápido</span>
            <div className="grid grid-cols-3 gap-1.5">
              {[
                { label: "Preciso", temp: 0.2, topP: 0.85 },
                { label: "Equilibrado", temp: 0.7, topP: 0.9 },
                { label: "Creativo", temp: 1.1, topP: 0.95 },
              ].map((p) => (
                <button
                  key={p.label}
                  onClick={() => onChange({ ...params, temperature: p.temp, topP: p.topP })}
                  className="rounded-md border border-[var(--fm-border)] bg-[var(--fm-bg)] py-1.5 text-xs hover:border-[var(--fm-accent)]"
                >
                  {p.label}
                </button>
              ))}
            </div>
          </div>

          <div>
            <div className="mb-1.5 flex justify-between text-xs">
              <span className="text-[var(--fm-text-muted)]">Temperatura</span>
              <span className="font-mono text-[var(--fm-accent)]">{params.temperature.toFixed(2)}</span>
            </div>
            <input
              type="range"
              min={0}
              max={2}
              step={0.05}
              value={params.temperature}
              onChange={(e) => onChange({ ...params, temperature: parseFloat(e.target.value) })}
              className="w-full accent-[var(--fm-accent)]"
            />
          </div>

          <div>
            <div className="mb-1.5 flex justify-between text-xs">
              <span className="text-[var(--fm-text-muted)]">Top-P</span>
              <span className="font-mono text-[var(--fm-accent)]">{params.topP.toFixed(2)}</span>
            </div>
            <input
              type="range"
              min={0.1}
              max={1}
              step={0.05}
              value={params.topP}
              onChange={(e) => onChange({ ...params, topP: parseFloat(e.target.value) })}
              className="w-full accent-[var(--fm-accent)]"
            />
          </div>

          <div>
            <label className="mb-1.5 block text-xs text-[var(--fm-text-muted)]">
              Ventana de contexto (tokens)
            </label>
            <input
              type="number"
              min={512}
              step={512}
              value={params.ctxSize}
              onChange={(e) =>
                onChange({ ...params, ctxSize: Math.max(512, parseInt(e.target.value || "0", 10)) })
              }
              className="mb-2 w-full rounded-md border border-[var(--fm-border)] bg-[var(--fm-bg)] px-2.5 py-1.5 font-mono text-xs focus:border-[var(--fm-accent)] focus:outline-none"
            />
            <div className="grid grid-cols-4 gap-1.5">
              {CTX_PRESETS.map((p) => (
                <button
                  key={p.label}
                  onClick={() => onChange({ ...params, ctxSize: p.value })}
                  className={
                    "rounded-md border py-1 font-mono text-[11px] " +
                    (params.ctxSize === p.value
                      ? "border-[var(--fm-accent)] bg-[var(--fm-accent)] text-[#11111b] font-semibold"
                      : "border-[var(--fm-border)] bg-[var(--fm-bg)] text-[var(--fm-text-muted)] hover:border-[var(--fm-accent)]")
                  }
                >
                  {p.label}
                </button>
              ))}
            </div>
          </div>

          <div>
            <label className="mb-1.5 block text-xs text-[var(--fm-text-muted)]">
              Límite de respuesta (tokens)
            </label>
            <input
              type="number"
              min={128}
              step={128}
              value={params.maxTokens}
              onChange={(e) =>
                onChange({ ...params, maxTokens: Math.max(128, parseInt(e.target.value || "0", 10)) })
              }
              className="w-full rounded-md border border-[var(--fm-border)] bg-[var(--fm-bg)] px-2.5 py-1.5 font-mono text-xs focus:border-[var(--fm-accent)] focus:outline-none"
            />
          </div>

          <div className="flex flex-col gap-1.5">
            <label className="text-xs text-[var(--fm-text-muted)]">Instrucciones del sistema</label>
            <textarea
              rows={5}
              value={params.systemPrompt}
              onChange={(e) => onChange({ ...params, systemPrompt: e.target.value })}
              placeholder="Define el tono o rol del asistente..."
              className="resize-none rounded-md border border-[var(--fm-border)] bg-[var(--fm-bg)] p-2.5 text-xs focus:border-[var(--fm-accent)] focus:outline-none"
            />
          </div>
        </div>
      </aside>
    </>
  );
}
