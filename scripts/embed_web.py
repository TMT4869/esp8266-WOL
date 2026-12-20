"""Compile the local Web UI into flash-resident byte arrays."""

from pathlib import Path
import gzip

Import("env")

assets = {
    "IndexHtml": "index.html",
    "StylesCss": "styles.css",
    "AppJs": "app.js",
}
project_dir = Path(env.subst("$PROJECT_DIR"))
generated_dir = Path(env.subst("$BUILD_DIR")) / "generated"
generated_dir.mkdir(parents=True, exist_ok=True)
env.Append(CPPPATH=[str(generated_dir)])


def array(name, data):
    rows = (
        "  " + ", ".join(f"0x{byte:02x}" for byte in data[i : i + 16]) + ","
        for i in range(0, len(data), 16)
    )
    return f"const uint8_t {name}[] PROGMEM = {{\n" + "\n".join(rows) + "\n};\n"


header = "#pragma once\n\nnamespace WebAssets {\n"
for name, filename in assets.items():
    source = project_dir / "web" / filename
    content = source.read_bytes()
    if not content:
        raise ValueError(f"Web asset is empty: {source}")
    header += array(name, content)
    header += array(name + "Gzip", gzip.compress(content, mtime=0))
header += "}\n"

output = generated_dir / "WebAssets.h"
if not output.exists() or output.read_text(encoding="ascii") != header:
    output.write_text(header, encoding="ascii")
