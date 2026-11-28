#pragma once

#include "protocol/byte_reader.hpp"

class IPlayHandler {
  public:
    virtual ~IPlayHandler() = default;
    virtual void handle_packet(int packet_id, ByteReader &reader) = 0;
    virtual void on_disconnect() = 0;
};
