import { useState } from "react";
import { X, Plus, Trash2, Check, Cpu } from "lucide-react";
import { registerModel, selectModel, deleteModel, type ModelEntry } from "../api/client";

interface Props {
  open: boolean;
  onClose: () => void;
  models: ModelEntry[];
  activeModelId: string;
  pin: string;
  onUpdate: (models: ModelEntry[], activeModelId: string) => void;
}

export function ModelManagerModal({ open, onClose, models, activeModelId, pin, onUpdate }: Props) {
  const [name, setName] = useState("");
  const [path, setPath] = useState("");
  const [provider, setProvider] = useState<ModelEntry["provider"]>("llama.cpp");
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState("");

  if (!open) return null;

  async function handleAdd(e: React.FormEvent) {
    e.preventDefault();
    if (!name.trim() || !path.trim()) return;
    setBusy(true);
    setError("");
    try {
      const data = await registerModel({ name: name.trim(), path: path.trim(), provider }, pin || undefined);
      onUpdate(data.models, data.activeModelId);
      setName("");
      setPath("");
    } catch (err) {
      setError((err as Error).message);
    } finally {
      setBusy(false);
    }
  }

  async function handleSelect(id: string) {
    try {
      const data = await selectModel(id, pin || undefined);
      onUpdate(data.models, data.activeModelId);
    } catch (err) {
      setError((err as Error).message);
    }
  }

  async function handleDelete(id: string) {
    try {
      const data = await deleteModel(id, pin || undefined);
      onUpdate(data.models, data.activeModelId);
    } catch (err) {
      setError((err as Error).message);
    }
  }

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/70 p-4 backdrop-blur-xs">
      <div className="flex w-full max-w-xl flex-col rounded-xl border border-[#313244] bg-[#181825] shadow-2xl">
        <div className="flex items-center justify-between border-b border-[#313244] px-5 py-3.5">
          <div className="flex items-center gap-2">
            <Cpu className="h-4 w-4 text-[#cba6f7]" />
            <h2 className="text-sm font-semibold">Gestor de Modelos</h2>
          </div>
          <button onClick={onClose} className="rounded-md p-1 text-[#a6adc8] hover:bg-[#313244]">
            <X className="h-4 w-4" />
          </button>
        </div>

        <form onSubmit={handleAdd} className="flex flex-col gap-3 border-b border-[#313244] p-5">
          <div className="grid grid-cols-1 gap-3 sm:grid-cols-3">
            <input
              type="text"
              placeholder="Nombre (ej. Qwen3 8B)"
              value={name}
              onChange={(e) => setName(e.target.value)}
              className="rounded-md border border-[#313244] bg-[#11111b] px-3 py-2 text-xs focus:border-[#cba6f7] focus:outline-none sm:col-span-2"
            />
            <select
              value={provider}
              onChange={(e) => setProvider(e.target.value as ModelEntry["provider"])}
              className="rounded-md border border-[#313244] bg-[#11111b] px-2.5 py-2 text-xs focus:border-[#cba6f7] focus:outline-none"
            >
              <option value="llama.cpp">llama.cpp (GGUF)</option>
              <option value="ollama">Ollama</option>
              <option value="openai-api">OpenAI API</option>
            </select>
          </div>
          <div className="flex gap-2">
            <input
              type="text"
              placeholder="Ruta absoluta al .gguf o URL"
              value={path}
              onChange={(e) => setPath(e.target.value)}
              className="flex-1 rounded-md border border-[#313244] bg-[#11111b] px-3 py-2 font-mono text-xs focus:border-[#cba6f7] focus:outline-none"
            />
            <button
              type="submit"
              disabled={busy || !name.trim() || !path.trim()}
              className="flex items-center gap-1.5 rounded-md bg-[#cba6f7] px-3.5 py-2 text-xs font-semibold text-[#11111b] hover:opacity-90 disabled:opacity-40"
            >
              <Plus className="h-3.5 w-3.5" /> Guardar
            </button>
          </div>
          {error && <p className="text-xs text-[#f38ba8]">Error: {error}</p>}
        </form>

        <div className="flex max-h-72 flex-col gap-2 overflow-y-auto p-5">
          {models.length === 0 ? (
            <p className="py-6 text-center text-xs text-[#a6adc8]">
              No hay modelos registrados en el servidor.
            </p>
          ) : (
            models.map((m) => {
              const active = m.id === activeModelId;
              return (
                <div
                  key={m.id}
                  className={
                    "flex items-center justify-between rounded-lg border px-3.5 py-2.5 " +
                    (active ? "border-[#cba6f7] bg-[#1e1e2e]" : "border-[#313244] bg-[#11111b]")
                  }
                >
                  <div className="min-w-0 pr-3">
                    <div className="flex items-center gap-2">
                      <span className="truncate text-xs font-semibold">{m.name}</span>
                      <span className="rounded bg-[#313244] px-1.5 py-0.5 font-mono text-[10px] text-[#a6adc8]">
                        {m.provider}
                      </span>
                    </div>
                    <div className="truncate font-mono text-[11px] text-[#a6adc8]">{m.path}</div>
                  </div>
                  <div className="flex shrink-0 items-center gap-1.5">
                    {!active ? (
                      <button
                        onClick={() => handleSelect(m.id)}
                        className="rounded-md border border-[#313244] bg-[#1e1e2e] px-2.5 py-1 text-xs hover:border-[#cba6f7]"
                      >
                        Usar
                      </button>
                    ) : (
                      <span className="flex items-center gap-1 px-2 text-xs font-medium text-[#a6e3a1]">
                        <Check className="h-3.5 w-3.5" /> Activo
                      </span>
                    )}
                    <button
                      onClick={() => handleDelete(m.id)}
                      className="rounded-md p-1.5 text-[#a6adc8] hover:text-[#f38ba8]"
                      title="Eliminar"
                    >
                      <Trash2 className="h-3.5 w-3.5" />
                    </button>
                  </div>
                </div>
              );
            })
          )}
        </div>
      </div>
    </div>
  );
}
