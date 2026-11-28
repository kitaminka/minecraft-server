#pragma once

#include "protocol/play_handler.hpp"
class IServerBridge {
  public:
    virtual ~IServerBridge() = default;
    virtual void on_play_disconnect(IPlayHandler* handler);
};
