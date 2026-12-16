import { THEME_PRESETS } from "../../themes/presets";
import type { ThemePalette } from "../../types/chat";

interface AppearanceViewProps {
  theme: ThemePalette;
  onSelectTheme: (t: ThemePalette) => void;
  fontSize: number;
  onFontSizeChange: (size: number) => void;
}

export function AppearanceView({
  theme,
  onSelectTheme,
  fontSize,
  onFontSizeChange,
}: AppearanceViewProps) {
  return (
    <div className="flex-1 overflow-y-auto p-4 sm:p-8">
      <div className="mx-auto flex max-w-4xl flex-col gap-6">
        <div>
          <h2 className="text-xl font-bold">Apariencia y Temas</h2>
          <p className="mt-1 text-xs text-[var(--fm-text-muted)]">
            Personaliza la paleta de colores y el tamaño de lectura en tiempo real.
          </p>
        </div>

        <section className="rounded-xl border border-[var(--fm-border)] bg-[var(--fm-sidebar)] p-5">
          <h3 className="mb-4 text-sm font-semibold">Temas predefinidos</h3>
          <div className="grid grid-cols-1 gap-3 sm:grid-cols-2 lg:grid-cols-3">
            {THEME_PRESETS.map((preset) => {
              const selected = preset.id === theme.id;
              return (
                <button
                  key={preset.id}
                  onClick={() => onSelectTheme(preset)}
                  className={
                    "flex flex-col items-start gap-2.5 rounded-xl border p-3.5 text-left transition-colors " +
                    (selected
                      ? "border-[var(--fm-accent)] bg-[var(--fm-surface)]"
                      : "border-[var(--fm-border)] bg-[var(--fm-bg)] hover:border-[var(--fm-accent)]/60")
                  }
                >
                  <span className="text-xs font-semibold">{preset.name}</span>
                  <div className="flex items-center gap-1.5">
                    {[preset.bgBase, preset.bgSurface, preset.accent, preset.userBubble].map((c, i) => (
                      <span
                        key={i}
                        className="h-4 w-4 rounded-full border border-white/15"
                        style={{ backgroundColor: c }}
                      />
                    ))}
                  </div>
                </button>
              );
            })}
          </div>
        </section>

        <section className="rounded-xl border border-[var(--fm-border)] bg-[var(--fm-sidebar)] p-5">
          <h3 className="mb-4 text-sm font-semibold">Tamaño de texto</h3>
          <div className="flex items-center gap-4">
            <input
              type="range"
              min={12}
              max={20}
              step={1}
              value={fontSize}
              onChange={(e) => onFontSizeChange(parseInt(e.target.value, 10))}
              className="flex-1 accent-[var(--fm-accent)]"
            />
            <span className="w-12 text-right font-mono text-xs text-[var(--fm-accent)]">
              {fontSize} px
            </span>
          </div>
        </section>
      </div>
    </div>
  );
}
