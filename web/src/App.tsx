import { useCallback, useEffect, useRef, useState } from "react";
import { getHealth, getModels, selectModel, streamChat, type ModelEntry } from "./api/client";
import type { ActiveTab, Attachment, ChatMessage, InferenceParams, ThemePalette } from "./types/chat";
import { THEME_PRESETS } from "./themes/presets";
import { Sidebar } from "./components/layout/Sidebar";
import { Header } from "./components/layout/Header";
import { InspectorPanel } from "./components/layout/InspectorPanel";
import { ChatComposer } from "./components/chat/ChatComposer";
import { ModelsView } from "./components/views/ModelsView";
import { AppearanceView } from "./components/views/AppearanceView";

export function App() {
  const [activeTab, setActiveTab] = useState<ActiveTab>("chat");
  const [messages, setMessages] = useState<ChatMessage[]>([]);
  const [input, setInput] = useState("");
  const [attachment, setAttachment] = useState<Attachment | null>(null);
  const [models, setModels] = useState<ModelEntry[]>([]);
  const [activeModelId, setActiveModelId] = useState("");
  const [pin, setPin] = useState("");
  const [serverOnline, setServerOnline] = useState(false);
  const [engineName, setEngineName] = useState("Desconectado");
  const [streaming, setStreaming] = useState(false);

  const [sidebarOpen, setSidebarOpen] = useState(false);
  const [inspectorOpen, setInspectorOpen] = useState(false);
  const [theme, setTheme] = useState<ThemePalette>(THEME_PRESETS[0]);
  const [fontSize, setFontSize] = useState(14);
  const [params, setParams] = useState<InferenceParams>({
    temperature: 0.7,
    topP: 0.9,
    maxTokens: 2048,
    ctxSize: 8192,
    systemPrompt: "",
  });

  const abortRef = useRef<AbortController | null>(null);
  const bottomRef = useRef<HTMLDivElement | null>(null);

  const refreshServer = useCallback(() => {
    getHealth()
      .then((h) => {
        setServerOnline(h.status === "ok");
        setEngineName(h.engine || "Motor activo");
      })
      .catch(() => {
        setServerOnline(false);
        setEngineName("Desconectado");
      });

    getModels(pin || undefined)
      .then((d) => {
        setModels(d.models);
        setActiveModelId(d.activeModelId);
      })
      .catch(() => {});
  }, [pin]);

  useEffect(() => {
    refreshServer();
  }, [refreshServer]);

  useEffect(() => {
    bottomRef.current?.scrollIntoView({ behavior: "smooth" });
  }, [messages]);

  async function handleSelectModel(id: string) {
    setActiveModelId(id);
    try {
      const data = await selectModel(id, pin || undefined);
      setModels(data.models);
      setActiveModelId(data.activeModelId);
    } catch {}
  }

  async function handleSend() {
    const text = input.trim();
    if ((!text && !attachment) || streaming) return;

    const displayContent = text || `Archivo adjunto: ${attachment?.name}`;
    const userMsg: ChatMessage = {
      id: crypto.randomUUID(),
      role: "user",
      content: displayContent,
      attachmentName: attachment?.name,
    };
    const assistantId = crypto.randomUUID();
    setMessages((prev) => [...prev, userMsg, { id: assistantId, role: "assistant", content: "" }]);

    const fullPrompt = [
      params.systemPrompt.trim(),
      attachment ? `[Documento adjunto: ${attachment.name}]\n${attachment.content}` : "",
      text,
    ]
      .filter(Boolean)
      .join("\n\n");

    setInput("");
    setAttachment(null);
    setStreaming(true);

    const controller = new AbortController();
    abortRef.current = controller;

    try {
      await streamChat(
        {
          message: fullPrompt,
          model: activeModelId || "default",
          temperature: params.temperature,
          ctx_size: params.ctxSize,
        },
        (token) => {
          setMessages((prev) =>
            prev.map((m) => (m.id === assistantId ? { ...m, content: m.content + token } : m))
          );
        },
        pin || undefined,
        controller.signal
      );
    } catch (err) {
      if ((err as Error).name !== "AbortError") {
        setMessages((prev) =>
          prev.map((m) =>
            m.id === assistantId
              ? { ...m, content: `${m.content}\nNo se pudo completar la respuesta. Verifica la conexión con el servicio.` }
              : m
          )
        );
      }
    } finally {
      setStreaming(false);
      abortRef.current = null;
    }
  }

  const themeVars = {
    "--fm-bg": theme.bgBase,
    "--fm-sidebar": theme.bgSidebar,
    "--fm-surface": theme.bgSurface,
    "--fm-border": theme.border,
    "--fm-accent": theme.accent,
    "--fm-user-bubble": theme.userBubble,
    "--fm-text": theme.textPrimary,
    "--fm-text-muted": theme.textSecondary,
  } as React.CSSProperties;

  return (
    <div
      style={{ ...themeVars, fontSize }}
      className="flex h-dvh w-screen overflow-hidden bg-[var(--fm-bg)] text-[var(--fm-text)]"
    >
      <Sidebar
        open={sidebarOpen}
        onClose={() => setSidebarOpen(false)}
        activeTab={activeTab}
        onTabChange={setActiveTab}
        onNewChat={() => setMessages([])}
        pin={pin}
        onPinChange={setPin}
        serverOnline={serverOnline}
        engineName={engineName}
      />

      <main className="flex min-w-0 flex-1 flex-col">
        <Header
          models={models}
          activeModelId={activeModelId}
          onSelectModel={handleSelectModel}
          onClearChat={() => setMessages([])}
          onOpenSidebar={() => setSidebarOpen(true)}
          inspectorOpen={inspectorOpen}
          onToggleInspector={() => setInspectorOpen((v) => !v)}
        />

        {activeTab === "chat" && (
          <>
            <div className="flex-1 overflow-y-auto px-3 py-4 sm:px-6 sm:py-6">
              <div className="mx-auto flex max-w-3xl flex-col gap-4">
                {messages.length === 0 ? (
                  <div className="flex flex-col items-center py-20 text-center sm:py-28">
                    <img
                      src="/brand/frontermind-icon_negative@256x256.svg"
                      alt="FronterMind"
                      className="mb-4 h-12 w-12 rounded-xl border border-[var(--fm-border)] bg-[var(--fm-sidebar)] p-2"
                    />
                    <p className="text-base font-semibold">¿En qué puedo ayudarte hoy?</p>
                    <p className="mt-1.5 max-w-sm text-xs text-[var(--fm-text-muted)]">
                      Escribe una consulta o adjunta un documento para comenzar.
                    </p>
                  </div>
                ) : (
                  messages.map((m) => (
                    <div
                      key={m.id}
                      className={"flex " + (m.role === "user" ? "justify-end" : "justify-start")}
                    >
                      <div
                        className={
                          "max-w-[90%] whitespace-pre-wrap break-words rounded-2xl px-4 py-3 leading-relaxed sm:max-w-[82%] " +
                          (m.role === "user"
                            ? "bg-[var(--fm-user-bubble)] text-[#11111b]"
                            : "border border-[var(--fm-border)] bg-[var(--fm-surface)] text-[var(--fm-text)]")
                        }
                      >
                        {m.attachmentName && (
                          <div className="mb-1.5 text-[11px] font-semibold opacity-80">
                            Archivo: {m.attachmentName}
                          </div>
                        )}
                        {m.content || "..."}
                      </div>
                    </div>
                  ))
                )}
                <div ref={bottomRef} />
              </div>
            </div>

            <ChatComposer
              value={input}
              onChange={setInput}
              attachment={attachment}
              onAttach={setAttachment}
              onSend={handleSend}
              onStop={() => abortRef.current?.abort()}
              streaming={streaming}
            />
          </>
        )}

        {activeTab === "models" && (
          <ModelsView
            models={models}
            activeModelId={activeModelId}
            pin={pin}
            serverOnline={serverOnline}
            engineName={engineName}
            onUpdate={(ms, id) => {
              setModels(ms);
              setActiveModelId(id);
            }}
            onRefresh={refreshServer}
          />
        )}

        {activeTab === "appearance" && (
          <AppearanceView
            theme={theme}
            onSelectTheme={setTheme}
            fontSize={fontSize}
            onFontSizeChange={setFontSize}
          />
        )}
      </main>

      {activeTab === "chat" && (
        <InspectorPanel
          open={inspectorOpen}
          onClose={() => setInspectorOpen(false)}
          params={params}
          onChange={setParams}
        />
      )}
    </div>
  );
}
