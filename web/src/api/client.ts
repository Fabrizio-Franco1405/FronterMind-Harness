export interface HealthResponse {
  status: string;
  engine: string;
}

export interface ModelEntry {
  id: string;
  name: string;
  path: string;
  provider: "llama.cpp" | "ollama" | "openai-api";
}

export interface ModelsResponse {
  activeModelId: string;
  models: ModelEntry[];
}

export interface ChatPayload {
  message: string;
  model: string;
  temperature: number;
  ctx_size: number;
}

function buildHeaders(pin?: string): HeadersInit {
  const headers: Record<string, string> = { "Content-Type": "application/json" };
  if (pin) headers["X-FM-PIN"] = pin;
  return headers;
}

export async function getHealth(): Promise<HealthResponse> {
  const res = await fetch("/api/health");
  if (!res.ok) throw new Error("HTTP " + res.status);
  return res.json();
}

export async function getModels(pin?: string): Promise<ModelsResponse> {
  const res = await fetch("/api/models", { headers: buildHeaders(pin) });
  if (!res.ok) throw new Error("HTTP " + res.status);
  return res.json();
}

export async function registerModel(
  payload: Omit<ModelEntry, "id">,
  pin?: string
): Promise<ModelsResponse> {
  const res = await fetch("/api/models", {
    method: "POST",
    headers: buildHeaders(pin),
    body: JSON.stringify(payload),
  });
  if (!res.ok) throw new Error("HTTP " + res.status);
  return res.json();
}

export async function selectModel(id: string, pin?: string): Promise<ModelsResponse> {
  const res = await fetch("/api/models/select", {
    method: "POST",
    headers: buildHeaders(pin),
    body: JSON.stringify({ id }),
  });
  if (!res.ok) throw new Error("HTTP " + res.status);
  return res.json();
}

export async function deleteModel(id: string, pin?: string): Promise<ModelsResponse> {
  const res = await fetch("/api/models?id=" + encodeURIComponent(id), {
    method: "DELETE",
    headers: buildHeaders(pin),
  });
  if (!res.ok) throw new Error("HTTP " + res.status);
  return res.json();
}

export async function streamChat(
  payload: ChatPayload,
  onToken: (token: string) => void,
  pin?: string,
  signal?: AbortSignal
): Promise<void> {
  const res = await fetch("/api/chat", {
    method: "POST",
    headers: buildHeaders(pin),
    body: JSON.stringify(payload),
    signal,
  });
  if (!res.ok) throw new Error("HTTP " + res.status);
  if (!res.body) return;

  const reader = res.body.getReader();
  const decoder = new TextDecoder();
  while (true) {
    const { done, value } = await reader.read();
    if (done) break;
    const chunk = decoder.decode(value, { stream: true });
    if (chunk) onToken(chunk);
  }
}
