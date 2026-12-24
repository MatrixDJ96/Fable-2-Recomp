// fable_2 - Unpacks the game's shader bank for pipeline_list.h, with the zlib-ng the game's own
// inflate uses (src/core/hotfunc/zlib/). Apart from the header, so its test needs no zlib.
#include "pipeline_list.h"

#include <zlib-ng.h>

namespace fable2::pipelinelist {
namespace {

constexpr size_t kMaxBankBytes = 16u << 20;  // the unpacked bank has 1.8 MB

}  // namespace

// The blocks of a .sbk one after the other. Each is a big-endian size and a zlib stream that ends
// with a sync flush instead of an end mark; the first follows the bank's index.
Bytes UnpackBank(const Bytes& bank) {
  auto size_at = [&](size_t at) {
    return uint32_t(bank[at]) << 24 | uint32_t(bank[at + 1]) << 16 | uint32_t(bank[at + 2]) << 8 | bank[at + 3];
  };
  auto is_block = [&](size_t at) {
    static constexpr uint8_t kFlush[] = {0, 0, 0xFF, 0xFF};
    if (at + 10 > bank.size() || bank[at + 4] != 0x78 || bank[at + 5] != 0xDA) return false;
    const size_t size = size_at(at);
    return size >= 6 && size <= bank.size() - at - 4 && !std::memcmp(&bank[at + size], kFlush, 4);
  };
  size_t at = 0;
  while (at + 10 <= bank.size() && !is_block(at)) ++at;
  Bytes out;
  while (is_block(at)) {
    const size_t size = size_at(at);
    zng_stream z{};
    if (zng_inflateInit(&z) != Z_OK) return {};
    z.next_in = bank.data() + at + 4;
    z.avail_in = uint32_t(size);
    int result = Z_OK;
    while (result == Z_OK && out.size() < kMaxBankBytes) {
      const size_t begin = out.size();
      out.resize(begin + 0x10000);
      z.next_out = out.data() + begin;
      z.avail_out = 0x10000;
      result = zng_inflate(&z, Z_SYNC_FLUSH);
      out.resize(out.size() - z.avail_out);
      if (z.avail_in == 0 && z.avail_out != 0) break;
    }
    zng_inflateEnd(&z);
    if (result != Z_OK && result != Z_STREAM_END && result != Z_BUF_ERROR) return {};
    at += 4 + size;
  }
  return out;
}

}  // namespace fable2::pipelinelist
