// The project's list of pipelines added to the player's shader cache (src/core/pipeline_list.h),
// on made-up files. No game files or GPU needed.
#include <cstring>
#include <filesystem>
#include <string>

#include "catch_amalgamated.hpp"
#include "pipeline_list.h"

namespace pl = fable2::pipelinelist;
using pl::Bytes;

// The test's bank is not packed.
Bytes pl::UnpackBank(const Bytes& bank) { return bank; }

namespace {

constexpr uint32_t kRecord = 68;
const Bytes kShaderHeader = {'X', 'E', 'S', 'H', 1, 2, 3, 4};
const Bytes kPipelineHeader = {'X', 'E', 'P', 'S', 0, 0, 0, 0, 5, 6, 7, 8};

template <typename T>
void Put(Bytes& out, T value) {
  const size_t at = out.size();
  out.resize(at + sizeof(T));
  std::memcpy(&out[at], &value, sizeof(T));
}
void Append(Bytes& out, const Bytes& more) { out.insert(out.end(), more.begin(), more.end()); }

const Bytes kBank = {9, 9, 9, 9, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3};
const Bytes kVertexCode = {1, 1, 1, 1, 7, 7, 7, 7};  // at 4 in the bank, its second dword changed
const Bytes kPixelCode = {3, 3, 3, 3};

Bytes Pipeline(uint64_t vertex, uint64_t pixel, uint8_t state = 0) {
  Bytes record;
  Put(record, uint64_t(42));
  Put(record, vertex);
  Put(record, uint64_t(0));
  Put(record, pixel);
  record.resize(kRecord, state);
  return record;
}

Bytes MakeList(const std::vector<Bytes>& pipelines) {
  Bytes list;
  Put(list, pl::kMagic);
  Put(list, kRecord);
  Put(list, uint32_t(2));
  Put(list, uint32_t(pipelines.size()));
  Append(list, kShaderHeader);
  Append(list, kPipelineHeader);
  Put(list, uint64_t(100));
  Put(list, uint32_t(2));
  Put(list, uint32_t(4));
  Put(list, pl::Fnv1a(kVertexCode.data(), kVertexCode.size()));
  Put(list, uint32_t(1));
  Put(list, uint32_t(1));
  Put(list, uint32_t(0x07070707));
  Put(list, uint64_t(200));
  Put(list, uint32_t(0x80000001));
  Put(list, uint32_t(12));
  Put(list, pl::Fnv1a(kPixelCode.data(), kPixelCode.size()));
  Put(list, uint32_t(0));
  for (const Bytes& pipeline : pipelines) Append(list, pipeline);
  return list;
}

Bytes ShaderRecord(uint64_t hash, uint32_t size_and_type, const Bytes& code) {
  Bytes record;
  Put(record, hash);
  Put(record, size_and_type);
  Append(record, code);
  return record;
}

Bytes Join(std::initializer_list<Bytes> parts) {
  Bytes all;
  for (const Bytes& part : parts) Append(all, part);
  return all;
}

}  // namespace

TEST_CASE("A list is added to the shader cache", "[pipeline-list]") {
  const auto list = pl::ParseList(MakeList({Pipeline(100, 200), Pipeline(100, 0), Pipeline(100, 999)}));
  REQUIRE(list);
  const Bytes vertex = ShaderRecord(100, 2, kVertexCode), pixel = ShaderRecord(200, 0x80000001, kPixelCode);

  SECTION("a cache that isn't there gets the code from the bank and the pipelines that have it") {
    Bytes shaders, pipelines;
    const auto added = pl::Merge(*list, kBank, shaders, pipelines);
    CHECK(added.shaders == 2);
    CHECK(added.pipelines == 2);
    CHECK(shaders == Join({kShaderHeader, vertex, pixel}));
    CHECK(pipelines == Join({kPipelineHeader, Pipeline(100, 200), Pipeline(100, 0)}));
    // The next start finds everything in place.
    const auto again = pl::Merge(*list, kBank, shaders, pipelines);
    CHECK(again.shaders + again.pipelines == 0);
  }

  SECTION("the player's own entries stay, and a record cut short goes") {
    const Bytes own = ShaderRecord(300, 1, {5, 5, 5, 5});
    Bytes shaders = Join({kShaderHeader, own, {1, 2, 3}});
    Bytes pipelines = Join({kPipelineHeader, Pipeline(300, 0), Pipeline(100, 0), {1, 2, 3}});
    const auto added = pl::Merge(*list, kBank, shaders, pipelines);
    CHECK(added.pipelines == 1);
    CHECK(shaders == Join({kShaderHeader, own, vertex, pixel}));
    CHECK(pipelines == Join({kPipelineHeader, Pipeline(300, 0), Pipeline(100, 0), Pipeline(100, 200)}));
  }

  SECTION("a cache of an older SDK version, which the SDK would empty, starts again") {
    Bytes shaders = Join({{'X', 'E', 'S', 'H', 1, 1, 9, 9}, ShaderRecord(300, 1, {5, 5, 5, 5})});
    Bytes pipelines = Join({{'X', 'E', 'P', 'S', 0, 0, 0, 0, 5, 6, 7, 7}, Pipeline(300, 0)});
    const auto added = pl::Merge(*list, kBank, shaders, pipelines);
    CHECK(added.pipelines == 2);
    CHECK(shaders == Join({kShaderHeader, vertex, pixel}));
    CHECK(pipelines == Join({kPipelineHeader, Pipeline(100, 200), Pipeline(100, 0)}));
  }

  SECTION("a cache of a newer SDK version is left alone") {
    Bytes shaders = {'X', 'E', 'S', 'H', 9, 9, 9, 9}, pipelines;
    const auto added = pl::Merge(*list, kBank, shaders, pipelines);
    CHECK(added.shaders + added.pipelines == 0);
    CHECK(shaders == Bytes{'X', 'E', 'S', 'H', 9, 9, 9, 9});
  }

  SECTION("another edition's bank gives nothing instead of wrong code") {
    Bytes other = kBank, shaders, pipelines;
    other[4] = 0;
    const auto added = pl::Merge(*list, other, shaders, pipelines);
    CHECK(added.unknown_shaders == 1);
    CHECK(added.pipelines == 0);
    CHECK(shaders == Join({kShaderHeader, pixel}));
    shaders.clear();
    CHECK(pl::Merge(*list, {}, shaders, pipelines).unknown_shaders == 2);
  }
}

TEST_CASE("A damaged list is refused", "[pipeline-list]") {
  const Bytes good = MakeList({Pipeline(100, 200)});
  REQUIRE(pl::ParseList(good));
  for (size_t size = 0; size < good.size(); ++size) CHECK_FALSE(pl::ParseList(Bytes(good.begin(), good.begin() + size)));
}

TEST_CASE("The cache files are written only when something is missing", "[pipeline-list]") {
  namespace fs = std::filesystem;
  const fs::path root = fs::temp_directory_path() / "fable2-pipeline-list";
  fs::remove_all(root);
  fs::create_directories(root / "data" / "Shaders");
  REQUIRE(pl::ReplaceFile(root / "list.bin", MakeList({Pipeline(100, 200)})));
  REQUIRE(pl::ReplaceFile(root / "data" / "Shaders" / "ShadersRelease.sbk", kBank));
  const std::string driver = GENERATE("vk", "d3d12");
  const auto first = pl::AddToCache(root / "list.bin", driver, root, root / "cache");
  REQUIRE(first);
  CHECK(first->pipelines == 1);
  CHECK(fs::exists(root / "cache" / "shaders" / "shareable" / "4D5307F1.rtv.d3d12.xpso") == (driver == "d3d12"));
  CHECK(fs::exists(root / "cache" / "shaders" / "shareable" / "4D5307F1.fbo.vk.xpso") == (driver == "vk"));
  const auto second = pl::AddToCache(root / "list.bin", driver, root, root / "cache");
  REQUIRE(second);
  CHECK(second->shaders + second->pipelines == 0);
  CHECK_FALSE(pl::AddToCache(root / "missing.bin", driver, root, root / "cache"));
  fs::remove_all(root);
}
