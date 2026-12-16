import type { ActiveTab } from "../../types/chat";
import { FmIcon } from "../ui/FmIcon";

interface SidebarProps {
  open: boolean;
  onClose: () => void;
  activeTab: ActiveTab;
  onTabChange: (tab: ActiveTab) => void;
  onNewChat: () => void;
  pin: string;
  onPinChange: (pin: string) => void;
  serverOnline: boolean;
  engineName: string;
}

export function Sidebar({
  open,
  onClose,
  activeTab,
  onTabChange,
  onNewChat,
  pin,
  onPinChange,
  serverOnline,
  engineName,
}: SidebarProps) {
  const navItems: { id: ActiveTab; label: string; icon: string }[] = [
    { id: "chat", label: "Agente y Chat", icon: "misc/comment" },
    { id: "models", label: "Motor y Modelos", icon: "navigation/settings" },
    { id: "appearance", label: "Apariencia y Temas", icon: "misc/paint-palette" },
  ];

  return (
    <>
      {open && (
        <div onClick={onClose} className="fixed inset-0 z-30 bg-black/60 backdrop-blur-xs md:hidden" />
      )}

      <aside
        className={
          "fixed inset-y-0 left-0 z-40 flex w-64 shrink-0 flex-col border-r border-[var(--fm-border)] bg-[var(--fm-sidebar)] p-4 transition-transform duration-200 md:static md:translate-x-0 " +
          (open ? "translate-x-0" : "-translate-x-full")
        }
      >
        <div className="mb-6 flex items-center justify-between">
          <div className="flex items-center gap-2.5">
            <img
              src="/brand/frontermind-icon_negative@256x256.svg"
              alt="FronterMind"
              className="h-8 w-8 rounded-lg border border-[var(--fm-border)] bg-[var(--fm-bg)] p-1"
            />
            <div>
              <div className="text-sm font-bold leading-tight">FronterMind</div>
              <div className="font-mono text-[10px] tracking-wider text-[var(--fm-text-muted)]">
                ASISTENTE WEB
              </div>
            </div>
          </div>

          <button
            onClick={onClose}
            className="rounded-md p-1.5 text-[var(--fm-text-muted)] hover:bg-[var(--fm-surface)] md:hidden"
            aria-label="Cerrar menú"
          >
            <FmIcon name="action/close" size={16} />
          </button>
        </div>

        <button
          onClick={() => {
            onNewChat();
            onTabChange("chat");
            onClose();
          }}
          className="mb-5 flex items-center justify-center gap-2 rounded-lg border border-[var(--fm-border)] bg-[var(--fm-surface)] px-3 py-2 text-xs font-medium hover:border-[var(--fm-accent)]"
        >
          <FmIcon name="action/plus" size={16} />
          Nueva conversación
        </button>

        <span className="mb-2 px-2 font-mono text-[10px] font-semibold tracking-wider text-[var(--fm-text-muted)]">
          ESPACIO DE TRABAJO
        </span>

        <nav className="flex flex-col gap-1">
          {navItems.map((item) => {
            const active = activeTab === item.id;
            return (
              <button
                key={item.id}
                onClick={() => {
                  onTabChange(item.id);
                  onClose();
                }}
                className={
                  "flex items-center gap-2.5 rounded-lg px-3 py-2 text-left text-xs transition-colors " +
                  (active
                    ? "bg-[var(--fm-surface)] font-semibold text-[var(--fm-text)]"
                    : "text-[var(--fm-text-muted)] hover:bg-[var(--fm-surface)]/60 hover:text-[var(--fm-text)]")
                }
              >
                <FmIcon
                  name={item.icon}
                  size={16}
                  className={active ? "text-[var(--fm-accent)]" : ""}
                />
                {item.label}
              </button>
            );
          })}
        </nav>

        <div className="mt-auto flex flex-col gap-3 border-t border-[var(--fm-border)] pt-4">
          <div className="flex items-center gap-2 rounded-md border border-[var(--fm-border)] bg-[var(--fm-bg)] px-2.5 py-1.5">
            <FmIcon name="action/lock" size={16} className="text-[var(--fm-text-muted)]" />
            <input
              type="password"
              placeholder="PIN de acceso"
              value={pin}
              onChange={(e) => onPinChange(e.target.value)}
              className="w-full bg-transparent text-xs focus:outline-none"
            />
          </div>

          <div className="flex items-center gap-2 rounded-lg border border-[var(--fm-border)] bg-[var(--fm-bg)] px-3 py-2 text-xs">
            <span
              className={"h-2 w-2 shrink-0 rounded-full " + (serverOnline ? "bg-[#a6e3a1]" : "bg-[#f38ba8]")}
            />
            <FmIcon name="hardware/server" size={16} className="text-[var(--fm-text-muted)]" />
            <span className="truncate font-mono text-[11px]">
              {serverOnline ? engineName : "Desconectado"}
            </span>
          </div>
        </div>
      </aside>
    </>
  );
}
