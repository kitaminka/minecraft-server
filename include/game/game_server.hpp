#pragma once

#include "game/player.hpp"

#include <cstdint>
#include <memory>
#include <unordered_map>

class GameServer {
  public:
    ~GameServer();

  private:
    std::unordered_map<int32_t, std::unique_ptr<Player>> players;

};
