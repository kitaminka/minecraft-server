#pragma once

#include "game/player.hpp"
#include "io/timer.hpp"
#include "protocol/client_session.hpp"

#include <cstdint>
#include <string_view>
#include <unordered_map>

class GameServer {
public:
  GameServer(Epoll& epoll);
  ~GameServer();

  void add_player(ClientSession& session, std::string_view nickname, std::string_view uuid);
  void remove_player(int fd);

  void player_handle_packet(int fd, int packet_id, ByteReader& reader);
  std::string get_status_json();

private:
  std::unordered_map<int32_t, Player> players;
  std::unordered_map<int, int32_t> fd_to_entity_id;

  Epoll& epoll;
  Timer keep_alive_timer;

  int32_t next_entity_id{0};

  int32_t get_entity_id();

  void keep_alive_callback();
};
