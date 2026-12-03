#include "game/game_server.hpp"
#include "game/player.hpp"
#include "io/timer.hpp"
#include "protocol/client_session.hpp"

#include <chrono>
#include <cstdint>

GameServer::GameServer(Epoll& epoll)
    : epoll(epoll), keep_alive_timer(epoll, std::chrono::milliseconds(5000), [this]() { keep_alive_callback(); }) {}

GameServer::~GameServer() { players.clear(); }

void GameServer::keep_alive_callback() {
  for (auto& player : players) {
    player.second.keep_alive();
  }
}

void GameServer::add_player(ClientSession& session, std::string_view nickname, std::string_view uuid) {
  int32_t entity_id = get_entity_id();
  players.insert({entity_id, Player(session, entity_id, nickname, uuid)});
  fd_to_entity_id.insert({session.get_fd(), entity_id});
}

// Can be called without player created
void GameServer::remove_player(int fd) {
  auto it = fd_to_entity_id.find(fd);
  if (it == fd_to_entity_id.end()) {
    return;
  }
  players.erase(it->second);
  fd_to_entity_id.erase(fd);
}

int32_t GameServer::get_entity_id() {
  return next_entity_id++;
}

void GameServer::player_handle_packet(int fd, int packet_id, ByteReader &reader) {
  int32_t entity_id = fd_to_entity_id.at(fd);

  Player& player = players.at(entity_id);
  player.handle_packet(packet_id, reader);
}
