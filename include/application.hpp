#pragma once

#include "game/game_server.hpp"
#include "io/epoll.hpp"
#include "io/signal_handler.hpp"
#include "network/tcp_server.hpp"

class Application {
public:
  Application();

  void start();
  void stop();

private:
  Epoll epoll;
  SignalHandler signal_handler;
  GameServer game_server;
  TcpServer tcp_server;
};
