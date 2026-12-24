// fable_2 - The project's own lists of pipelines, one per driver, added to the player's shader cache.
//
// The SDK compiles at start what its two cache files name, so only what was already met is ready
// and everything new stalls a frame. assets/pipelines.<driver>.bin (made by
// tools/make_pipeline_list.py) holds the pipelines of a tour of the whole game, but not the
// shaders: for each one it says where the code lies in the player's own
// data/Shaders/ShadersRelease.sbk, and the fetch instructions the game rewrites when it binds
// the shader.
#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace fable2::pipelinelist {

using Bytes = std::vector<uint8_t>;

inline constexpr uint32_t kMagic = 0x4C503246;      // "F2PL"
inline constexpr size_t kShaderFileHeader = 8;      // of the SDK's .xsh: magic, version
inline constexpr size_t kPipelineFileHeader = 12;   // of its .xpso: magic, API, version
inline constexpr size_t kShaderRecordHeader = 12;   // code hash, size in dwords with the type on top
inline constexpr uint32_t kMaxShaderDwords = 0xFFFF;

struct Shader {
  uint64_t hash = 0;  // the SDK's, of the code
  uint32_t size_and_type = 0;
  uint32_t bank_offset = 0;
  uint64_t check = 0;  // Fnv1a of the code
  std::vector<std::pair<uint32_t, uint32_t>> patches;  // dword index, the dword as in memory
};

struct List {
  Bytes shader_header, pipeline_header;
  size_t pipeline_size = 0;
  std::vector<Shader> shaders;
  Bytes pipelines;
};

inline uint64_t Fnv1a(const uint8_t* data, size_t size) {
  uint64_t hash = 0xCBF29CE484222325ull;
  for (size_t i = 0; i < size; ++i) hash = (hash ^ data[i]) * 0x100000001B3ull;
  return hash;
}

template <typename T>
bool Read(const Bytes& bytes, size_t& at, T& value) {
  if (bytes.size() - at < sizeof(T)) return false;
  std::memcpy(&value, bytes.data() + at, sizeof(T));
  at += sizeof(T);
  return true;
}

inline std::optional<List> ParseList(const Bytes& bytes) {
  List list;
  size_t at = 0;
  uint32_t magic = 0, pipeline_size = 0, shaders = 0, pipelines = 0;
  if (!Read(bytes, at, magic) || magic != kMagic || !Read(bytes, at, pipeline_size) || !pipeline_size ||
      !Read(bytes, at, shaders) || !Read(bytes, at, pipelines) ||
      bytes.size() - at < kShaderFileHeader + kPipelineFileHeader)
    return std::nullopt;
  list.pipeline_size = pipeline_size;
  auto take = [&](size_t size) {
    Bytes part(bytes.begin() + at, bytes.begin() + at + size);
    at += size;
    return part;
  };
  list.shader_header = take(kShaderFileHeader);
  list.pipeline_header = take(kPipelineFileHeader);
  for (uint32_t i = 0; i < shaders; ++i) {
    Shader shader;
    uint32_t patches = 0;
    if (!Read(bytes, at, shader.hash) || !Read(bytes, at, shader.size_and_type) ||
        !Read(bytes, at, shader.bank_offset) || !Read(bytes, at, shader.check) || !Read(bytes, at, patches))
      return std::nullopt;
    const uint32_t dwords = shader.size_and_type & 0x7FFFFFFF;
    if (dwords > kMaxShaderDwords || patches > dwords) return std::nullopt;
    for (uint32_t p = 0; p < patches; ++p) {
      uint32_t index = 0, value = 0;
      if (!Read(bytes, at, index) || !Read(bytes, at, value) || index >= dwords) return std::nullopt;
      shader.patches.emplace_back(index, value);
    }
    list.shaders.push_back(std::move(shader));
  }
  if ((bytes.size() - at) != uint64_t(pipelines) * pipeline_size) return std::nullopt;
  list.pipelines = take(bytes.size() - at);
  return list;
}

// The unpacked contents of a .sbk (pipeline_list.cpp).
Bytes UnpackBank(const Bytes& bank);

// The shader's code as the game binds it, or nothing when this bank isn't the one of the list.
inline std::optional<Bytes> BuildCode(const Shader& shader, const Bytes& bank) {
  const size_t size = size_t(shader.size_and_type & 0x7FFFFFFF) * 4;
  if (shader.bank_offset > bank.size() || size > bank.size() - shader.bank_offset) return std::nullopt;
  Bytes code(bank.begin() + shader.bank_offset, bank.begin() + shader.bank_offset + size);
  for (const auto& [index, value] : shader.patches) std::memcpy(&code[size_t(index) * 4], &value, 4);
  if (Fnv1a(code.data(), code.size()) != shader.check) return std::nullopt;
  return code;
}

// The hashes in an .xsh, and where its last whole record ends.
inline std::pair<std::set<uint64_t>, size_t> ReadShaderFile(const Bytes& file) {
  std::set<uint64_t> hashes;
  size_t end = std::min(file.size(), kShaderFileHeader);
  while (true) {
    size_t at = end;
    uint64_t hash = 0;
    uint32_t size_and_type = 0;
    if (!Read(file, at, hash) || !Read(file, at, size_and_type)) break;
    const uint64_t size = uint64_t(size_and_type & 0x7FFFFFFF) * 4;
    if (size > file.size() - at) break;
    hashes.insert(hash);
    end = at + size_t(size);
  }
  return {std::move(hashes), end};
}

struct Added {
  size_t shaders = 0, pipelines = 0;
  size_t unknown_shaders = 0;  // not in this game's bank as the list expects them
};

// Adds what is missing to the contents of the two cache files (empty for a file that isn't there).
// A cache of an older version of the SDK starts again, as the SDK would empty it; one of a newer
// version is left alone.
inline Added Merge(const List& list, const Bytes& bank_file, Bytes& shader_file, Bytes& pipeline_file) {
  Added added;
  auto fits = [](Bytes& file, const Bytes& header) {
    // The version is the header's last four bytes, big-endian, so it compares byte by byte.
    if (file.size() < header.size() ||
        (std::equal(header.begin(), header.end() - 4, file.begin()) &&
         std::memcmp(&file[header.size() - 4], &header[header.size() - 4], 4) < 0))
      file = header;
    return std::equal(header.begin(), header.end(), file.begin());
  };
  if (!fits(shader_file, list.shader_header) || !fits(pipeline_file, list.pipeline_header)) return added;

  auto [present, shaders_end] = ReadShaderFile(shader_file);
  Bytes bank;
  bool unpacked = false;
  for (const Shader& shader : list.shaders) {
    if (present.contains(shader.hash)) continue;
    if (!std::exchange(unpacked, true)) bank = UnpackBank(bank_file);
    const auto code = BuildCode(shader, bank);
    if (!code) {
      ++added.unknown_shaders;
      continue;
    }
    if (added.shaders++ == 0) shader_file.resize(shaders_end);
    const size_t at = shader_file.size();
    shader_file.resize(at + kShaderRecordHeader);
    std::memcpy(&shader_file[at], &shader.hash, 8);
    std::memcpy(&shader_file[at + 8], &shader.size_and_type, 4);
    shader_file.insert(shader_file.end(), code->begin(), code->end());
    present.insert(shader.hash);
  }

  const size_t size = list.pipeline_size;
  auto records = [size](const Bytes& bytes, size_t begin) {
    std::vector<std::string> out;
    for (size_t at = begin; bytes.size() - at >= size; at += size)
      out.emplace_back(reinterpret_cast<const char*>(&bytes[at]), size);
    return out;
  };
  const auto old = records(pipeline_file, kPipelineFileHeader);
  std::set<std::string> known(old.begin(), old.end());
  pipeline_file.resize(kPipelineFileHeader + old.size() * size);
  for (const std::string& record : records(list.pipelines, 0)) {
    // A record: its own hash, the vertex shader's hash and variant, the pixel shader's.
    uint64_t vertex = 0, pixel = 0;
    if (size < 40) break;
    std::memcpy(&vertex, record.data() + 8, 8);
    std::memcpy(&pixel, record.data() + 24, 8);
    if (!present.contains(vertex) || (pixel && !present.contains(pixel)) || !known.insert(record).second) continue;
    pipeline_file.insert(pipeline_file.end(), record.begin(), record.end());
    ++added.pipelines;
  }
  return added;
}

inline Bytes ReadFile(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  return Bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// Through a second file, so a full disk or a crash leaves the player's cache as it was.
inline bool ReplaceFile(const std::filesystem::path& path, const Bytes& bytes) {
  std::filesystem::path temporary = path;
  temporary += ".tmp";
  std::ofstream out(temporary, std::ios::binary);
  out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
  out.close();
  std::error_code ec;
  if (out) std::filesystem::rename(temporary, path, ec);
  if (!out || ec) {
    std::error_code ignored;
    std::filesystem::remove(temporary, ignored);
    return false;
  }
  return true;
}

// `driver` is "vk" or "d3d12", as in the names of the SDK's files.
inline std::filesystem::path ListPath(const std::filesystem::path& exe_folder, std::string_view driver) {
  return exe_folder / "assets" / ("pipelines." + std::string(driver) + ".bin");
}

// Before the SDK opens the cache. Nothing when the list is missing or malformed, or a file can't be written.
inline std::optional<Added> AddToCache(const std::filesystem::path& list_path, std::string_view driver,
                                       const std::filesystem::path& game_root,
                                       const std::filesystem::path& cache_root) {
  const auto list = ParseList(ReadFile(list_path));
  if (!list) return std::nullopt;
  const auto folder = cache_root / "shaders" / "shareable";
  const auto shader_path = folder / "4D5307F1.xsh";
  const auto pipeline_path = folder / (driver == "d3d12" ? "4D5307F1.rtv.d3d12.xpso" : "4D5307F1.fbo.vk.xpso");
  Bytes shader_file = ReadFile(shader_path), pipeline_file = ReadFile(pipeline_path);
  const Added added =
      Merge(*list, ReadFile(game_root / "data" / "Shaders" / "ShadersRelease.sbk"), shader_file, pipeline_file);
  std::error_code ec;
  if (added.shaders || added.pipelines) std::filesystem::create_directories(folder, ec);
  if (added.shaders && !ReplaceFile(shader_path, shader_file)) return std::nullopt;
  if (added.pipelines && !ReplaceFile(pipeline_path, pipeline_file)) return std::nullopt;
  return added;
}

}  // namespace fable2::pipelinelist
