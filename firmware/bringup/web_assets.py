"""PlatformIO pre-script: the settings page in web/ as C arrays in web_assets.h, gzipped if that helps."""
import gzip
from pathlib import Path

ASSETS = {"index.html": "text/html; charset=utf-8", "jersey10.woff": "font/woff", "logo.svg": "image/svg+xml"}


def assets_header(web):
    arrays, table = "", ""
    for i, (name, kind) in enumerate(ASSETS.items()):
        raw = (web / name).read_bytes()
        packed = gzip.compress(raw, 9, mtime=0)
        zipped = len(packed) < len(raw)
        data = packed if zipped else raw
        path = "/" if name == "index.html" else f"/{name}"
        arrays += f"const uint8_t WEB_ASSET_{i}[] = {{{','.join(map(str, data))}}};\n"
        table += f'    {{"{path}", "{kind}", WEB_ASSET_{i}, sizeof WEB_ASSET_{i}, {str(zipped).lower()}}},\n'
    return ("#pragma once\n#include <stddef.h>\n#include <stdint.h>\n\n"
            "struct WebAsset {\n  const char *path, *type;\n  const uint8_t *data;\n  size_t size;\n  bool gzipped;\n};\n"
            f"{arrays}const WebAsset WEB_ASSETS[] = {{\n{table}}};\n")


if "Import" in globals():
    Import("env")  # noqa: F821
    out = Path(env.subst("$BUILD_DIR")) / "web" / "web_assets.h"  # noqa: F821
    header = assets_header(Path(env["PROJECT_DIR"]) / "web")  # noqa: F821
    out.parent.mkdir(parents=True, exist_ok=True)
    if not out.exists() or out.read_text() != header:
        out.write_text(header)
    env.Append(CPPPATH=[str(out.parent)])  # noqa: F821
