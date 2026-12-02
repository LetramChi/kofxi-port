#!/usr/bin/env python3
"""Lista de funciones de vulkan-1.dll a partir de los encabezados de Vulkan, para crear la biblioteca de
importacion de MinGW con llvm-dlltool (GitHub Actions compila para Windows desde Linux)."""
import re
import sys

include_dir, out = sys.argv[1], sys.argv[2]
names = set()
for header in ("vulkan_core.h", "vulkan_win32.h"):
    text = open(f"{include_dir}/vulkan/{header}", encoding="utf-8").read()
    names.update(re.findall(r"VKAPI_ATTR\s+\w+\s+VKAPI_CALL\s+(vk\w+)\s*\(", text))
with open(out, "w", encoding="ascii") as f:
    f.write("LIBRARY vulkan-1.dll\nEXPORTS\n")
    for name in sorted(names):
        f.write(name + "\n")
print(f"vulkan-1.def: {len(names)} funciones")
