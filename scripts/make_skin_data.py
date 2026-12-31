#!/usr/bin/env python3
"""LynxSkinData.h / .cpp for builds without CMake (scripts/build-windows-zig.sh): resources/skin's fonts and icons under
the names juce_add_binary_data gives them.   make_skin_data.py <output folder>"""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent / "resources" / "skin"
out = pathlib.Path(sys.argv[1])
files = sorted(root.glob("fonts/*.ttf")) + sorted(root.glob("icons/*.svg"))
names = [re.sub(r"[^A-Za-z0-9_]", "", f.name.replace(" ", "_").replace(".", "_")) for f in files]

header = ["#pragma once", "", "namespace lynxskindata", "{"]
body = ['#include "LynxSkinData.h"', "#include <cstring>", "", "namespace lynxskindata", "{"]
for f, name in zip(files, names):
    data = f.read_bytes()
    header += [f"extern const char* {name};", f"const int {name}Size = {len(data)};"]
    body.append(f"static const unsigned char {name}Bytes[] = {{{','.join(map(str, data))},0}};")
    body.append(f"const char* {name} = reinterpret_cast<const char*> ({name}Bytes);")
header += [f"const int namedResourceListSize = {len(files)};", "extern const char* namedResourceList[];",
           "extern const char* originalFilenames[];",
           "const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);", "}"]
body.append("const char* namedResourceList[] = {" + ",".join(f'"{n}"' for n in names) + "};")
body.append("const char* originalFilenames[] = {" + ",".join(f'"{f.name}"' for f in files) + "};")
body.append("const char* getNamedResource (const char* wanted, int& size)\n{")
body += [f'    if (std::strcmp (wanted, "{n}") == 0) {{ size = {n}Size; return {n}; }}' for n in names]
body += ["    size = 0;", "    return nullptr;", "}", "}"]
(out / "LynxSkinData.h").write_text("\n".join(header) + "\n")
(out / "LynxSkinData.cpp").write_text("\n".join(body) + "\n")
