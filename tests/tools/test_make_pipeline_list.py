"""Check what tools/make_pipeline_list.py writes for made-up shader caches and a made-up bank."""
import importlib.util
from pathlib import Path
import struct
import sys
import zlib

import pytest

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("make_pipeline_list", ROOT / "tools/make_pipeline_list.py")
maker = importlib.util.module_from_spec(spec)
sys.modules["make_pipeline_list"] = maker  # dataclass looks its module up there
spec.loader.exec_module(maker)

SHADERS, PIPELINES = b"XESH1234", b"XEPS00001234"
CODE = bytes(range(48))
BANK = bytes(200) + CODE + bytes(8)
CHANGED = CODE[:12] + b"\xaa" * 4 + CODE[16:]


def block(data):
    packer = zlib.compressobj(9)
    packed = packer.compress(data) + packer.flush(zlib.Z_SYNC_FLUSH)
    return struct.pack(">I", len(packed)) + packed


def pipeline(vertex, pixel=0, driver="vk"):
    return struct.pack("<QQQQ", 1, vertex, 2, pixel).ljust(maker.DRIVERS[driver][1], b"\0")


def write_cache(folder, shaders, pipelines, header=SHADERS, driver="vk"):
    folder.mkdir(parents=True)
    (folder / "4D5307F1.xsh").write_bytes(
        header + b"".join(struct.pack("<QI", key, len(code) // 4) + code for key, code in shaders.items()))
    (folder / maker.DRIVERS[driver][0]).write_bytes(PIPELINES + b"".join(pipelines))
    return folder


def describe_unpack_bank():
    def test_should_join_the_blocks_after_the_index():
        assert maker.unpack_bank(b"index x\xda" + block(b"a" * 70000) + block(b"b")) == b"a" * 70000 + b"b"

    def test_should_find_nothing_in_another_file():
        assert maker.unpack_bank(b"hello") == b""


def describe_find_code():
    @pytest.mark.parametrize("code, found", [(CODE, (200, [])), (CHANGED, (200, [3])), (b"\x77" * 48, None)])
    def test_should_tell_the_place_and_the_changed_dwords(code, found):
        assert maker.find_code(code, BANK, maker.index_bank(BANK)) == found


def describe_main():
    @pytest.mark.parametrize("driver", maker.DRIVERS)
    def test_should_merge_the_caches_and_leave_out_what_the_bank_lacks(driver, tmp_path, capsys):
        def pipe(*shaders):
            return pipeline(*shaders, driver=driver)

        (tmp_path / "data/Shaders").mkdir(parents=True)
        (tmp_path / "data/Shaders/ShadersRelease.sbk").write_bytes(b"index" + block(BANK))
        one = write_cache(tmp_path / "one", {1: CODE, 2: b"\x77" * 48}, [pipe(1), pipe(1, 2)], driver=driver)
        two = write_cache(tmp_path / "two", {1: CODE, 3: CHANGED}, [pipe(1), pipe(1, 3)], driver=driver)
        output = tmp_path / "list.bin"
        assert maker.main(["--driver", driver, "--game", str(tmp_path), "-o", str(output), str(one), str(two)]) == 0
        assert "2 of 3 shaders, 2 of 3 pipelines" in capsys.readouterr().out
        data = output.read_bytes()
        assert struct.unpack_from("<IIII", data) == (maker.MAGIC, maker.DRIVERS[driver][1], 2, 2)
        assert data.endswith(pipe(1) + pipe(1, 3))
        assert CODE not in data

    def test_should_refuse_caches_of_two_sdk_versions(tmp_path, capsys):
        (tmp_path / "data/Shaders").mkdir(parents=True)
        (tmp_path / "data/Shaders/ShadersRelease.sbk").write_bytes(block(BANK))
        one = write_cache(tmp_path / "one", {1: CODE}, [pipeline(1)])
        two = write_cache(tmp_path / "two", {1: CODE}, [pipeline(1)], header=b"XESH9999")
        output = tmp_path / "list.bin"
        assert maker.main(["--driver", "vk", "--game", str(tmp_path), "-o", str(output), str(one), str(two)]) == 1
        assert "another version" in capsys.readouterr().err
        assert not output.exists()
