#include "game/game_server.hpp"
#include "io/timer.hpp"

#include <chrono>

GameServer::GameServer(Epoll& epoll)
    : epoll(epoll), keep_alive_timer(epoll, std::chrono::milliseconds(5000), [this]() { keep_alive_callback(); }) {}

GameServer::~GameServer() { players.clear(); }

void GameServer::keep_alive_callback() {
  for (auto& player : players) {
    player.second->keep_alive();
  }
}
