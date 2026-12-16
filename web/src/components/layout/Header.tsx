import type { ModelEntry } from "../../api/client";
import { FmIcon } from "../ui/FmIcon";

interface HeaderProps {
  models: ModelEntry[];
  activeModelId: string;
  onSelectModel: (id: string) => void;
  onClearChat: () => void;
  onOpenSidebar: () => void;
  inspectorOpen: boolean;
  onToggleInspector: () => void;
}

export function Header({
  models,
  activeModelId,
  onSelectModel,
  onClearChat,
  onOpenSidebar,
  inspectorOpen,
  onToggleInspector,
}: HeaderProps) {
  return (
    <header className="flex items-center justify-between gap-2 border-b border-[#313244] bg-[#181825]/80 px-3 py-2.5 sm:px-6 sm:py-3">
      <div className="flex min-w-0 items-center gap-2.5">
        <button
          onClick={onOpenSidebar}
          className="rounded-md p-1.5 text-[#a6adc8] hover:bg-[#313244] hover:text-[#cdd6f4] md:hidden"
          aria-label="Abrir menú"
        >
          <FmIcon name="navigation/menu-burger" size={16} />
        </button>
        <h1 className="truncate text-sm font-semibold text-[#cdd6f4]">Agente Asistente</h1>
      </div>

      <div className="flex shrink-0 items-center gap-1.5 sm:gap-2">
        <select
          value={activeModelId}
          onChange={(e) => onSelectModel(e.target.value)}
          className="max-w-[140px] truncate rounded-md border border-[#313244] bg-[#11111b] px-2.5 py-1.5 text-xs text-[#cdd6f4] focus:border-[#cba6f7] focus:outline-none sm:max-w-[220px]"
        >
          {models.length === 0 ? (
            <option value="">Sin modelos</option>
          ) : (
            models.map((m) => (
              <option key={m.id} value={m.id}>
                {m.name}
              </option>
            ))
          )}
        </select>

        <button
          onClick={onClearChat}
          className="rounded-md p-1.5 text-[#a6adc8] hover:bg-[#313244] hover:text-[#f38ba8]"
          title="Limpiar chat"
        >
          <FmIcon name="action/trash" size={16} />
        </button>

        <button
          onClick={onToggleInspector}
          className={
            "rounded-md p-1.5 transition-colors " +
            (inspectorOpen
              ? "bg-[#313244] text-[#cba6f7]"
              : "text-[#a6adc8] hover:bg-[#313244] hover:text-[#cdd6f4]")
          }
          title="Parámetros de inferencia"
        >
          <FmIcon name="navigation/sliders-horizontal" size={16} />
        </button>
      </div>
    </header>
  );
}
