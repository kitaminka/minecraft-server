#pragma once

#include "protocol/play_handler.hpp"
#include <cstdint>

class Player : public IPlayHandler {
  public:
    Player(int32_t entity_id);

  private:
    int32_t entity_id;
};
