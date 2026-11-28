#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

class ByteWriter {
public:
  static int get_varint_size(int value);

  ByteWriter(std::vector<uint8_t>& buffer);

  void write_varint(int32_t value);
  void write_byte(uint8_t value);
  void write_int(int32_t value);
  void write_bool(bool value);
  void write_string(std::string_view value);
  void write_long(int64_t value);
  void write_float(float value);
  void write_double(double value);

private:
  std::vector<uint8_t>& buffer;

  void write_be(uint64_t value, int byte_count);
};
