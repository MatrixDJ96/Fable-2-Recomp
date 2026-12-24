#!/usr/bin/env python3
"""Make assets/pipelines.vk.bin or assets/pipelines.d3d12.bin, the pipelines every player starts with.

Reads the shader caches of one or more play sessions with that driver (4D5307F1.xsh and
4D5307F1.fbo.vk.xpso or 4D5307F1.rtv.d3d12.xpso in <data folder>/cache/shaders/shareable)
and writes what they hold, without the game's shader code: for each shader the place of its
code in the game's own data/Shaders/ShadersRelease.sbk and the dwords the game changes when
it binds the shader (the vertex layout). src/core/pipeline_list.h puts the code together
again on the player's computer. A shader that isn't in the bank, such as those built into
the program, is left out together with its pipelines, and counted.

usage: make_pipeline_list.py --driver vk|d3d12 --game <folder with data/> [-o <file>] <cache folder>...

Exit codes: 0 written, 1 a cache is missing or of another SDK version, or nothing was found.
"""
import argparse
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path
import re
import struct
import sys
import zlib

ROOT = Path(__file__).resolve().parents[1]
MAGIC = 0x4C503246  # "F2PL"
# The SDK's file, and the size of its PipelineStoredDescription (<driver>/pipeline_cache.h).
DRIVERS = {"vk": ("4D5307F1.fbo.vk.xpso", 68), "d3d12": ("4D5307F1.rtv.d3d12.xpso", 72)}
SHADER_HEADER, PIPELINE_HEADER = 8, 12
FLUSH = b"\x00\x00\xff\xff"
GRAM = 12  # one instruction
COMMON = 200  # an instruction found in more places than this says nothing about where a shader lies
# A shader with more changed dwords than this share isn't the one in the bank.
MAX_CHANGED = 0.4


@dataclass
class Cache:
    driver: str
    shader_header: bytes = b""
    pipeline_header: bytes = b""
    shaders: dict[int, tuple[int, bytes]] = field(default_factory=dict)  # hash: size and type, code
    pipelines: dict[bytes, None] = field(default_factory=dict)  # in the order they were met


def unpack_bank(bank: bytes) -> bytes:
    """The blocks of a .sbk one after the other: a big-endian size and a zlib stream without an end mark."""
    def size(at: int) -> int:
        return struct.unpack_from(">I", bank, at)[0]

    starts = (m.start() - 4 for m in re.finditer(b"\x78\xda", bank) if m.start() >= 4)
    at = next((s for s in starts if bank[s + size(s):s + 4 + size(s)] == FLUSH), len(bank))
    out = []
    while at + 4 < len(bank) and bank[at + 4:at + 6] == b"\x78\xda":
        out.append(zlib.decompressobj().decompress(bank[at + 4:at + 4 + size(at)]))
        at += 4 + size(at)
    return b"".join(out)


def read_cache(folder: Path, cache: Cache) -> None:
    """Add a session's cache. Raises ValueError when it is of another version than the ones before."""
    shaders = (folder / "4D5307F1.xsh").read_bytes()
    name, pipeline_bytes = DRIVERS[cache.driver]
    pipelines = (folder / name).read_bytes()
    headers = shaders[:SHADER_HEADER], pipelines[:PIPELINE_HEADER]
    if cache.shader_header and headers != (cache.shader_header, cache.pipeline_header):
        raise ValueError(f"{folder} is from another version of the SDK")
    if (len(pipelines) - PIPELINE_HEADER) % pipeline_bytes:
        raise ValueError(f"{folder}: the pipelines aren't {pipeline_bytes} bytes each")
    cache.shader_header, cache.pipeline_header = headers
    at = SHADER_HEADER
    while at + 12 <= len(shaders):
        key, size_and_type = struct.unpack_from("<QI", shaders, at)
        end = at + 12 + (size_and_type & 0x7FFFFFFF) * 4
        if end > len(shaders):
            break
        cache.shaders[key] = size_and_type, shaders[at + 12:end]
        at = end
    for at in range(PIPELINE_HEADER, len(pipelines), pipeline_bytes):
        cache.pipelines[pipelines[at:at + pipeline_bytes]] = None


def index_bank(bank: bytes) -> dict[bytes, list[int]]:
    index = defaultdict(list)
    for at in range(0, len(bank) - GRAM + 1, 4):
        index[bank[at:at + GRAM]].append(at)
    return index


def find_code(code: bytes, bank: bytes, index: dict[bytes, list[int]]) -> tuple[int, list[int]] | None:
    """Where the shader lies in the bank and which of its dwords differ there, or None."""
    votes = Counter()
    for at in range(0, len(code) - GRAM + 1, GRAM):
        places = index.get(code[at:at + GRAM], ())
        if len(places) < COMMON:
            votes.update(place - at for place in places)
    best = None
    for offset, _ in votes.most_common(400):
        if offset < 0 or offset + len(code) > len(bank):
            continue
        changed = [i // 4 for i in range(0, len(code), 4) if code[i:i + 4] != bank[offset + i:offset + i + 4]]
        if best is None or len(changed) < len(best[1]):
            best = offset, changed
        if not changed:
            break
    return best if best and len(best[1]) * 4 <= len(code) * MAX_CHANGED else None


def fnv1a(data: bytes) -> int:
    value = 0xCBF29CE484222325
    for byte in data:
        value = (value ^ byte) * 0x100000001B3 & 0xFFFFFFFFFFFFFFFF
    return value


def build_list(cache: Cache, bank: bytes) -> tuple[bytes, int, int]:
    """The file, and how many shaders and pipelines are in it."""
    index = index_bank(bank)
    shaders = {}
    for key, (size_and_type, code) in cache.shaders.items():
        if found := find_code(code, bank, index):
            offset, changed = found
            shaders[key] = struct.pack("<QIIQI", key, size_and_type, offset, fnv1a(code), len(changed)) + b"".join(
                struct.pack("<I", i) + code[i * 4:i * 4 + 4] for i in changed)
    pipelines = []
    for record in cache.pipelines:
        vertex, _, pixel = struct.unpack_from("<QQQ", record, 8)
        if vertex in shaders and (not pixel or pixel in shaders):
            pipelines.append(record)
    header = struct.pack("<IIII", MAGIC, DRIVERS[cache.driver][1], len(shaders), len(pipelines))
    return (header + cache.shader_header + cache.pipeline_header + b"".join(shaders.values()) + b"".join(pipelines),
            len(shaders), len(pipelines))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--driver", choices=DRIVERS, required=True, help="the driver the caches were made with")
    parser.add_argument("--game", type=Path, required=True, help="the folder with the game's data/")
    parser.add_argument("-o", "--output", type=Path, help="default: assets/pipelines.<driver>.bin")
    parser.add_argument("caches", nargs="+", type=Path, help="cache/shaders/shareable of a play session")
    args = parser.parse_args(argv)
    output = args.output or ROOT / f"assets/pipelines.{args.driver}.bin"
    cache = Cache(args.driver)
    try:
        bank = unpack_bank((args.game / "data/Shaders/ShadersRelease.sbk").read_bytes())
        for folder in args.caches:
            read_cache(folder, cache)
    except (OSError, ValueError) as error:
        print(f"make_pipeline_list: {error}", file=sys.stderr)
        return 1
    data, shaders, pipelines = build_list(cache, bank)
    if not pipelines:
        print("make_pipeline_list: no pipeline has its shaders in the game's bank", file=sys.stderr)
        return 1
    output.write_bytes(data)
    print(f"{output}: {shaders} of {len(cache.shaders)} shaders, {pipelines} of {len(cache.pipelines)} "
          f"pipelines, {len(data)} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
