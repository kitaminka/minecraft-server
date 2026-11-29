#pragma once

#include <cstdint>

class Player {
public:
  Player(int32_t entity_id);

  void keep_alive();

private:
  int32_t entity_id;
};
