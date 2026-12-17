#!/usr/bin/env python3
import pathlib, re, sys

root = pathlib.Path(__file__).resolve().parent.parent
i18n_cpp = (root / "src/ui/viewmodels/I18nManager.cpp").read_text(encoding="utf-8")

def extract_keys(fn_name: str) -> set[str]:
    m = re.search(rf"I18nManager::{fn_name}\(\)\s*\{{([\s\S]*?)\n\}}", i18n_cpp)
    if not m:
        print(f"[i18n ERROR] No se encontró {fn_name} en I18nManager.cpp", file=sys.stderr)
        sys.exit(1)
    return set(re.findall(r"\{\s*\"([A-Za-z0-9_]+)\"\s*,", m.group(1)))

es_keys = extract_keys("spanishStrings")
en_keys = extract_keys("englishStrings")

used_keys: dict[str, list[str]] = {}
for qml in (root / "src/ui/qml").rglob("*.qml"):
    text = qml.read_text(encoding="utf-8")
    for k in re.findall(r"i18n\.t\.([A-Za-z0-9_]+)", text):
        used_keys.setdefault(k, []).append(str(qml.relative_to(root)))

errors = []
if es_keys != en_keys:
    if es_keys - en_keys:
        errors.append(f"Claves faltantes en englishStrings(): {sorted(es_keys - en_keys)}")
    if en_keys - es_keys:
        errors.append(f"Claves faltantes en spanishStrings(): {sorted(en_keys - es_keys)}")

for k, files in sorted(used_keys.items()):
    if k not in es_keys or k not in en_keys:
        errors.append(f"Clave usada en QML pero NO definida en I18nManager: {k} (en {sorted(set(files))})")

if errors:
    print("[i18n CHECK FAILED]", file=sys.stderr)
    for e in errors:
        print("  -", e, file=sys.stderr)
    sys.exit(1)

print(f"[i18n CHECK OK] {len(used_keys)} claves QML verificadas contra ES ({len(es_keys)}) y EN ({len(en_keys)}).")

