import { useEffect, useRef } from "react";
import type { ChatMessage } from "../../types/chat";

interface MessageListProps {
  messages: ChatMessage[];
}

export function MessageList({ messages }: MessageListProps) {
  const bottomRef = useRef<HTMLDivElement | null>(null);

  useEffect(() => {
    bottomRef.current?.scrollIntoView({ behavior: "smooth" });
  }, [messages]);

  return (
    <div className="flex-1 overflow-y-auto px-3 py-4 sm:px-6 sm:py-6">
      <div className="mx-auto flex max-w-3xl flex-col gap-4">
        {messages.length === 0 ? (
          <div className="flex flex-col items-center py-20 text-center sm:py-28">
            <img
              src="/brand/frontermind-icon_negative@256x256.svg"
              alt="FronterMind"
              className="mb-4 h-12 w-12 rounded-xl border border-[#313244] bg-[#181825] p-2"
            />
            <p className="text-base font-semibold text-[#cdd6f4]">¿En qué estamos trabajando hoy?</p>
            <p className="mt-1.5 max-w-sm text-xs text-[#a6adc8]">
              Conecta el servidor con <code className="text-[#cba6f7]">just server-lan</code> para
              consultar desde tu PC o celular.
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
                  "max-w-[90%] whitespace-pre-wrap break-words rounded-2xl px-3.5 py-2.5 text-sm leading-relaxed sm:max-w-[82%] sm:px-4 sm:py-3 " +
                  (m.role === "user"
                    ? "bg-[#89b4fa] text-[#11111b]"
                    : "border border-[#313244] bg-[#1e1e2e] text-[#cdd6f4]")
                }
              >
                {m.content || "..."}
              </div>
            </div>
          ))
        )}
        <div ref={bottomRef} />
      </div>
    </div>
  );
}
