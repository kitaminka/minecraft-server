#pragma once

#include "protocol/byte_reader.hpp"
#include "protocol/client_session.hpp"

#include <cstdint>
#include <string>
#include <chrono>

class Player {
public:
  Player(ClientSession& session, int32_t entity_id, std::string_view username, std::string_view uuid);

  void keep_alive();

  void handle_packet(int packet_id, ByteReader& reader);

private:
  static constexpr int KEEP_ALIVE_SECONDS = 30;

  int32_t entity_id;
  std::string username;
  std::string uuid;

  std::chrono::steady_clock::time_point last_keep_alive{std::chrono::steady_clock::now()};
  bool keep_alive_replied{true};

  ClientSession& session;

  void handle_keep_alive(ByteReader& reader);

  int64_t to_timestamp(std::chrono::steady_clock::time_point time);

  void send_keep_alive(std::chrono::steady_clock::time_point now);
};
