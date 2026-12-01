#!/usr/bin/env python3
import pathlib
import struct
import sys

def read_words(path):
    data = pathlib.Path(path).read_bytes()
    if len(data) % 4:
        raise SystemExit(f"{path}: SPIR-V byte count is not divisible by four")
    return struct.unpack("<" + "I" * (len(data) // 4), data)

def emit_array(name, words):
    values = ",\n    ".join(
        ", ".join(f"0x{word:08x}u" for word in words[i:i + 8])
        for i in range(0, len(words), 8)
    )
    return f"inline constexpr std::uint32_t {name}[] = {{\n    {values}\n}};\n"

vertex = read_words(sys.argv[1])
fragment = read_words(sys.argv[2])
output = pathlib.Path(sys.argv[3])
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(
    "#pragma once\n#include <cstdint>\nnamespace kryongl::shaders {\n"
    + emit_array("TriangleVertex", vertex)
    + emit_array("TriangleFragment", fragment)
    + "} // namespace kryongl::shaders\n",
    encoding="utf-8"
)
