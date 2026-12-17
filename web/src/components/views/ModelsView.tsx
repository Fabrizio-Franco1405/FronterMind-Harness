import { useState } from "react";
import { registerModel, selectModel, deleteModel, type ModelEntry } from "../../api/client";
import { FmIcon } from "../ui/FmIcon";

interface ModelsViewProps {
  models: ModelEntry[];
  activeModelId: string;
  pin: string;
  serverOnline: boolean;
  engineName: string;
  onUpdate: (models: ModelEntry[], activeModelId: string) => void;
  onRefresh: () => void;
}

export function ModelsView({
  models,
  activeModelId,
  pin,
  serverOnline,
  engineName,
  onUpdate,
  onRefresh,
}: ModelsViewProps) {
  const [name, setName] = useState("");
  const [path, setPath] = useState("");
  const [provider, setProvider] = useState<ModelEntry["provider"]>("llama.cpp");
  const [busy, setBusy] = useState(false);
  const [error, setError] = useState("");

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
      setError("No se pudo conectar con el servidor (" + (err as Error).message + ").");
    } finally {
      setBusy(false);
    }
  }

  return (
    <div className="flex-1 overflow-y-auto p-4 sm:p-8">
      <div className="mx-auto flex max-w-4xl flex-col gap-6">
        <div className="flex flex-wrap items-center justify-between gap-3">
          <div>
            <h2 className="text-xl font-bold">Motor de Inferencia y Modelos</h2>
            <p className="mt-1 text-xs text-[var(--fm-text-muted)]">
              Administra los modelos disponibles y el estado del servicio.
            </p>
          </div>
          <button
            onClick={onRefresh}
            className="flex items-center gap-2 rounded-lg border border-[var(--fm-border)] bg-[var(--fm-surface)] px-3.5 py-2 text-xs font-medium hover:border-[var(--fm-accent)]"
          >
            <FmIcon name="action/refresh" size={16} />
            Actualizar estado
          </button>
        </div>

        <section className="rounded-xl border border-[var(--fm-border)] bg-[var(--fm-sidebar)] p-5">
          <div className="flex items-center justify-between">
            <div className="flex items-center gap-2.5">
              <span
                className={"h-2.5 w-2.5 rounded-full " + (serverOnline ? "bg-[#a6e3a1]" : "bg-[#f38ba8]")}
              />
              <span className="text-sm font-semibold">
                {serverOnline ? "Servicio activo" : "Servicio sin conexión"}
              </span>
            </div>
            <span className="rounded-md bg-[var(--fm-surface)] px-2.5 py-1 font-mono text-xs text-[var(--fm-text-muted)]">
              {engineName}
            </span>
          </div>
        </section>

        <section className="rounded-xl border border-[var(--fm-border)] bg-[var(--fm-sidebar)] p-5">
          <h3 className="mb-4 text-sm font-semibold">Añadir modelo</h3>
          <form onSubmit={handleAdd} className="flex flex-col gap-3">
            <div className="grid grid-cols-1 gap-3 sm:grid-cols-3">
              <input
                type="text"
                placeholder="Nombre visible (ej. Qwen3 8B)"
                value={name}
                onChange={(e) => setName(e.target.value)}
                className="rounded-lg border border-[var(--fm-border)] bg-[var(--fm-bg)] px-3 py-2 text-xs focus:border-[var(--fm-accent)] focus:outline-none sm:col-span-2"
              />
              <select
                value={provider}
                onChange={(e) => setProvider(e.target.value as ModelEntry["provider"])}
                className="rounded-lg border border-[var(--fm-border)] bg-[var(--fm-bg)] px-3 py-2 text-xs focus:border-[var(--fm-accent)] focus:outline-none"
              >
                <option value="llama.cpp">Archivo local (GGUF)</option>
                <option value="ollama">Ollama</option>
                <option value="openai-api">API compatible</option>
              </select>
            </div>
            <div className="flex flex-col gap-2 sm:flex-row">
              <input
                type="text"
                placeholder="Ruta del archivo o dirección del modelo"
                value={path}
                onChange={(e) => setPath(e.target.value)}
                className="flex-1 rounded-lg border border-[var(--fm-border)] bg-[var(--fm-bg)] px-3 py-2 font-mono text-xs focus:border-[var(--fm-accent)] focus:outline-none"
              />
              <button
                type="submit"
                disabled={busy || !name.trim() || !path.trim()}
                className="flex items-center justify-center gap-1.5 rounded-lg bg-[var(--fm-accent)] px-4 py-2 text-xs font-semibold text-[#11111b] hover:opacity-90 disabled:opacity-40"
              >
                <FmIcon name="action/plus" size={16} />
                Guardar modelo
              </button>
            </div>
            {error && <p className="text-xs text-[#f38ba8]">{error}</p>}
          </form>
        </section>

        <section className="rounded-xl border border-[var(--fm-border)] bg-[var(--fm-sidebar)] p-5">
          <h3 className="mb-4 text-sm font-semibold">Biblioteca de modelos ({models.length})</h3>
          {models.length === 0 ? (
            <p className="py-8 text-center text-xs text-[var(--fm-text-muted)]">
              Aún no hay modelos configurados. Añade uno arriba para comenzar.
            </p>
          ) : (
            <div className="flex flex-col gap-2.5">
              {models.map((m) => {
                const active = m.id === activeModelId;
                return (
                  <div
                    key={m.id}
                    className={
                      "flex flex-wrap items-center justify-between gap-3 rounded-lg border px-4 py-3 " +
                      (active
                        ? "border-[#a6e3a1] bg-[var(--fm-surface)]"
                        : "border-[var(--fm-border)] bg-[var(--fm-bg)]")
                    }
                  >
                    <div className="min-w-0 flex-1">
                      <div className="flex items-center gap-2">
                        <span className="truncate text-sm font-semibold">{m.name}</span>
                        <span className="rounded bg-[var(--fm-surface)] px-1.5 py-0.5 font-mono text-[10px] text-[var(--fm-text-muted)]">
                          {m.provider}
                        </span>
                      </div>
                      <div className="truncate font-mono text-[11px] text-[var(--fm-text-muted)]">
                        {m.path}
                      </div>
                    </div>

                    <div className="flex items-center gap-2">
                      {active ? (
                        <span className="rounded-md border border-[#a6e3a1]/40 bg-[#a6e3a1]/15 px-3 py-1 text-xs font-medium text-[#a6e3a1]">
                          Seleccionado
                        </span>
                      ) : (
                        <button
                          onClick={async () => {
                            const data = await selectModel(m.id, pin || undefined);
                            onUpdate(data.models, data.activeModelId);
                          }}
                          className="rounded-md bg-[#a6e3a1] px-3 py-1 text-xs font-semibold text-[#11111b] hover:opacity-90"
                        >
                          Seleccionar
                        </button>
                      )}
                      <button
                        onClick={async () => {
                          const data = await deleteModel(m.id, pin || undefined);
                          onUpdate(data.models, data.activeModelId);
                        }}
                        className="rounded-md p-1.5 text-[var(--fm-text-muted)] hover:text-[#f38ba8]"
                        title="Eliminar modelo"
                      >
                        <FmIcon name="action/trash" size={16} />
                      </button>
                    </div>
                  </div>
                );
              })}
            </div>
          )}
        </section>
      </div>
    </div>
  );
}
