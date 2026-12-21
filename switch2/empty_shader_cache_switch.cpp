// blur-nx Switch 2 (sw2 branch): an empty built-in shader table. Every game shader, and its numbers, come from the
// web installer's deko3d_glsl.bin (version 2) beside the NRO (banjo_renut_deko3d.cpp InstalledShaderTable), made from
// the player's own files. No game data in the NRO.
#include "renut_engine/gpu/shaders/shader_cache.h"

ShaderCacheEntry g_shaderCacheEntries[1] = {};
ShaderVertexInput g_shaderVertexInputs[1] = {};
ShaderLiteral g_shaderLiterals[1] = {};
const uint8_t g_compressedDxilCache[] = {0};
const size_t g_dxilCacheCompressedSize = 0;
const size_t g_dxilCacheDecompressedSize = 0;
const uint8_t g_compressedSpirvCache[] = {0};
const size_t g_spirvCacheCompressedSize = 0;
const size_t g_spirvCacheDecompressedSize = 0;
const size_t g_shaderCacheEntryCount = 0;
extern const uint32_t g_shaderCacheLayout = 7;
