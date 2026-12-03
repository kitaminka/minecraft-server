#pragma once

#include "game/game_server.hpp"
#include "io/epoll.hpp"
#include "io/signal_handler.hpp"
#include "network/tcp_server.hpp"
#include "protocol/client_session.hpp"
#include <unordered_map>

class Application {
public:
  Application();

  void start();
  void stop();

private:
  Epoll epoll;
  SignalHandler signal_handler;
  GameServer game_server;
  std::unordered_map<int, ClientSession> sessions;
  TcpServer tcp_server;

  TcpServer::Callbacks create_tcp_server_callbacks();
  ClientSession::Callbacks create_client_session_callbacks();

  const ClientSession::Callbacks client_session_callbacks{create_client_session_callbacks()};
};
