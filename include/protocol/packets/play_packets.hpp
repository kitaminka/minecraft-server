#pragma once

#include "protocol/byte_writer.hpp"
#include "protocol/byte_reader.hpp"
#include "world/chunk_structs.hpp"

#include <cstdint>
#include <string>
#include <vector>

enum class Dimension { Nether = -1, Overworld = 0, End = 1 };

enum class Difficulty { Peaceful, Easy, Normal, Hard };

namespace serverbound {
  struct KeepAlive {
    static constexpr int ID = 0x0B;

    int64_t keep_alive_id;

    static KeepAlive read(ByteReader& reader) { return {.keep_alive_id = reader.read_long()}; }
  };
}

namespace clientbound {
  struct JoinGame {
    static constexpr int ID = 0x23;

    int32_t entity_id;
    uint8_t gamemode{0};
    Dimension dimension{Dimension::Overworld};
    Difficulty difficulty{Difficulty::Peaceful};
    uint8_t max_players{0};
    std::string level_type{"default"};
    bool reduced_debug_info{false};

    void write(ByteWriter& writer) const {
      writer.write_int(entity_id);
      writer.write_byte(gamemode);
      writer.write_int(static_cast<int32_t>(dimension));
      writer.write_byte(static_cast<uint8_t>(difficulty));
      writer.write_byte(max_players);
      writer.write_string(level_type);
      writer.write_bool(reduced_debug_info);
    }
  };

  struct PlayerAbilities {
    static constexpr int ID = 0x2C;

    uint8_t flags{0};
    float flying_speed{0.05F};
    float view_modifier{0.1F};

    void write(ByteWriter& writer) const {
      writer.write_byte(flags);
      writer.write_float(flying_speed);
      writer.write_float(view_modifier);
    }
  };

  struct PlayerPositionAndLook {
    static constexpr int ID = 0x2F;

    double x{0};
    double y{0};
    double z{0};
    float yaw{0};
    float pitch{0};
    uint8_t flags{0};
    int teleport_id;

    void write(ByteWriter& writer) const {
      writer.write_double(x);
      writer.write_double(y);
      writer.write_double(z);
      writer.write_float(yaw);
      writer.write_float(pitch);
      writer.write_byte(flags);
      writer.write_varint(teleport_id);
    }
  };

  struct KeepAlive {
    static constexpr int ID = 0x1F;

    int64_t keep_alive_id;

    void write(ByteWriter& writer) const { writer.write_long(keep_alive_id); }
  };

  struct ChunkData {
    static constexpr int ID = 0x20;

    int32_t chunk_x{0};
    int32_t chunk_z{0};

    bool all_sections{true};

    int32_t sections_mask{0x1};

    int32_t data_size;

    world::Chunk chunk;

    int32_t block_entity_count{0}; // Does not support block entities

    void write(ByteWriter& writer) const {
      writer.write_int(chunk_x);
      writer.write_int(chunk_z);
      writer.write_bool(all_sections);
      writer.write_varint(sections_mask);


      writer.write_varint(block_entity_count);
    }
  };
}
