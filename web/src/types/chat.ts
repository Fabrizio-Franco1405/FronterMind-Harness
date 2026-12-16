export type ActiveTab = "chat" | "models" | "appearance";

export interface Attachment {
  name: string;
  content: string;
  size: number;
}

export interface ChatMessage {
  id: string;
  role: "user" | "assistant";
  content: string;
  attachmentName?: string;
}

export interface InferenceParams {
  temperature: number;
  topP: number;
  maxTokens: number;
  ctxSize: number;
  systemPrompt: string;
}

export interface ThemePalette {
  id: string;
  name: string;
  bgBase: string;
  bgSidebar: string;
  bgSurface: string;
  border: string;
  accent: string;
  userBubble: string;
  textPrimary: string;
  textSecondary: string;
}
