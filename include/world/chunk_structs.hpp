#pragma once

#include <cstdint>
#include <vector>
#include <array>

namespace world {
struct ChunkSection {
  uint8_t bits_per_block{13}; // Global palette
  uint32_t palette_length{0}; // Does not support custom palette

  uint32_t blocks_size{832};
  std::vector<uint64_t> blocks{std::vector<uint64_t>(blocks_size, 0)}; // Air

  std::vector<uint8_t> block_light{std::vector<uint8_t>(4096 / 2, 0xFF)};

  std::vector<uint8_t> sky_light{std::vector<uint8_t>(4096 / 2, 0xFF)};
};

struct Chunk {
  std::vector<ChunkSection> data;
  std::array<uint8_t, 256> biomes;

  Chunk() {
    biomes.fill(1); // Plains biome
  }
};
}
