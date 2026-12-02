#pragma once

#include "game/player.hpp"
#include "io/timer.hpp"

#include <cstdint>
#include <unordered_map>

class GameServer {
public:
  GameServer(Epoll& epoll);
  ~GameServer();

private:
  std::unordered_map<int32_t, Player> players;

  Epoll& epoll;
  Timer keep_alive_timer;

  void keep_alive_callback();
};
