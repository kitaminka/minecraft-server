#pragma once

#include "protocol/byte_reader.hpp"
#include "protocol/client_session.hpp"
#include <cstdint>
#include <string>

class Player {
public:
  Player(ClientSession& session, int32_t entity_id, std::string_view username, std::string_view uuid);

  void keep_alive();

  void handle_packet(int packet_id, ByteReader& reader);

private:
  int32_t entity_id;
  std::string username;
  std::string uuid;

  ClientSession& session;
};
