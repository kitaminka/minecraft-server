#include <chrono>
#include <cstdint>

#include "game/player.hpp"
#include "log/logger.hpp"
#include "protocol/client_session.hpp"
#include "protocol/packets/play_packets.hpp"

void Player::keep_alive() {
  auto now = std::chrono::steady_clock::now();

  if (!keep_alive_replied &&
      std::chrono::duration_cast<std::chrono::seconds>(now - last_keep_alive) > std::chrono::seconds(KEEP_ALIVE_SECONDS)) {
    session.close();
    return;
  }

  if (keep_alive_replied) {
    send_keep_alive(now);
  }
}

void Player::send_keep_alive(std::chrono::steady_clock::time_point now) {
  clientbound::KeepAlive keep_alive_packet;
  keep_alive_packet.keep_alive_id = to_timestamp(now);
  session.send_packet(keep_alive_packet);
  last_keep_alive = now;
  keep_alive_replied = false;
}

Player::Player(ClientSession& session, int32_t entity_id, std::string_view username, std::string_view uuid)
    : entity_id(entity_id), username(username), uuid(uuid), session(session) {
  clientbound::JoinGame join_packet;
  join_packet.entity_id = entity_id;
  session.send_packet(join_packet);

  clientbound::PlayerAbilities abilities_packet;
  session.send_packet(abilities_packet);

  clientbound::PlayerPositionAndLook pos_packet;
  pos_packet.teleport_id = 1;
  pos_packet.y = 80;
  session.send_packet(pos_packet);
}

void Player::handle_packet(int packet_id, ByteReader& reader) {
  switch (packet_id) {
  case serverbound::KeepAlive::ID:
    handle_keep_alive(reader);
    break;
  }
}

void Player::handle_keep_alive(ByteReader& reader) {
  if (keep_alive_replied) {
    session.close();
    return;
  }

  auto packet = serverbound::KeepAlive::read(reader);
  if (to_timestamp(last_keep_alive) != packet.keep_alive_id) {
    session.close();
    return;
  }

  logger::debug("{} player succesfully replied to keep alive", username);
  keep_alive_replied = true;
}

int64_t Player::to_timestamp(std::chrono::steady_clock::time_point time) {
  return std::chrono::duration_cast<std::chrono::milliseconds>(time.time_since_epoch()).count();
}
