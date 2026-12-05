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
  if (it == fd_to_entity_id.end())
    return;
  players.erase(it->second);
  fd_to_entity_id.erase(fd);
}

int32_t GameServer::get_entity_id() {
  return next_entity_id++;
}

void GameServer::player_handle_packet(int fd, int packet_id, ByteReader &reader) {
  auto it_id = fd_to_entity_id.find(fd);
  if (it_id != fd_to_entity_id.end())
    return;

  auto it_player = players.find(it_id->second);
  if (it_player != players.end())
    return;
  it_player->second.handle_packet(packet_id, reader);
}

std::string GameServer::get_status_json() {
  const std::string status = R"json({
    "version": {
      "name": "1.12.2",
      "protocol": 340
    },
    "players": {
      "max": 20,
      "online": 1,
      "sample": []
    },
    "description": {
      "text": "Hello, world!"
    },
    "favicon": "",
    "enforcesSecureChat": false
  })json";

  return status;
}
