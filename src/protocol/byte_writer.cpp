#include "protocol/byte_writer.hpp"
#include <bit>
#include <cstdint>

ByteWriter::ByteWriter(std::vector<uint8_t>& buffer) : buffer(buffer) {}

void ByteWriter::write_varint(int32_t value) {
  auto uvalue = static_cast<uint32_t>(value);
  while ((uvalue & ~0x7F) != 0) {
    write_byte((uvalue & 0x7F) | 0x80);
    uvalue = uvalue >> 7;
  }
  write_byte(uvalue);
}

void ByteWriter::write_byte(uint8_t value) { buffer.push_back(value); }

void ByteWriter::write_string(std::string_view value) {
  write_varint(value.size());
  buffer.insert(buffer.end(), value.begin(), value.end());
}

void ByteWriter::write_long(int64_t value) { write_be(std::bit_cast<uint64_t>(value), sizeof(value)); }

void ByteWriter::write_int(int32_t value) { write_be(std::bit_cast<uint32_t>(value), sizeof(value)); }

void ByteWriter::write_float(float value) { write_be(std::bit_cast<uint32_t>(value), sizeof(value)); }

void ByteWriter::write_double(double value) { write_be(std::bit_cast<uint64_t>(value), sizeof(value)); }

void ByteWriter::write_bool(bool value) { write_byte(value); }

void ByteWriter::write_be(uint64_t value, int byte_count) {
  for (int i = (byte_count - 1) * 8; i >= 0; i -= 8) {
    write_byte((value >> i) & 0xFF);
  }
}
