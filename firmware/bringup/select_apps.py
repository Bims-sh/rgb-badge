"""PlatformIO pre-script: builds only the apps and the saver's scenes that an env asks for.

custom_apps: the apps, named as in the badge's menu; the menu keeps its own order.
custom_scenes: the scenes, named as SCENE_* in src/apps/app_saver.h, shown in the order given.
Either may be left out for all of them. Writes apps_selected.h and scenes_selected.h, which
src/core/apps.h and src/apps/app_saver.h then use instead of their own lists.
"""
import re
from pathlib import Path


def chosen(option, text, known):
    names = list(dict.fromkeys(name.upper() for name in re.split(r"[\s,]+", text) if name))
    unknown = [name for name in names if name not in known]
    if unknown or not names:
        raise ValueError(f"{option}: unknown {', '.join(unknown) or '(empty list)'}; there are {', '.join(known)}")
    return names


def selected_header(apps_h, text):
    known = re.findall(r"APP_(\w+)", re.search(r"BADGE_APPS\[\] = \{(.*?)\}", apps_h, re.S).group(1))
    wanted = chosen("custom_apps", text, known)
    names = [name for name in known if name in wanted]
    includes = "".join(f'#include "apps/app_{name.lower()}.h"\n' for name in names)
    return f'#pragma once\n{includes}\nconst BadgeApp BADGE_APPS[] = {{{", ".join(f"APP_{name}" for name in names)}}};\n'


def selected_scenes(saver_h, text):
    known = re.findall(r"constexpr SaverScene SCENE_(\w+)", saver_h)
    return "".join(f"SCENE_{name},\n" for name in chosen("custom_scenes", text, known))


def configure(env):
    src = Path(env.subst("$PROJECT_SRC_DIR"))
    generated = Path(env.subst("$BUILD_DIR")) / "generated"
    generated.mkdir(parents=True, exist_ok=True)
    env.Append(CPPPATH=[str(generated)])
    for option, source, make, name, define in (
        ("custom_apps", src / "core" / "apps.h", selected_header, "apps_selected.h", "BADGE_SELECTED_APPS"),
        ("custom_scenes", src / "apps" / "app_saver.h", selected_scenes, "scenes_selected.h", "BADGE_SELECTED_SCENES"),
    ):
        text = env.GetProjectOption(option, None)
        if text is None:
            continue
        header, out = make(source.read_text(), text), generated / name
        if not out.exists() or out.read_text() != header:
            out.write_text(header)
        env.Append(CPPDEFINES=[define])


if "Import" in globals():
    Import("env")  # noqa: F821
    configure(env)  # noqa: F821
