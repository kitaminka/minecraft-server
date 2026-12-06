#include "game/player.hpp"
#include "log/logger.hpp"
#include "protocol/client_session.hpp"
#include "protocol/packets/play_packets.hpp"

void Player::keep_alive() {
  logger::debug("Keep alive for {}", username);
  clientbound::ServerKeepAlive keep_alive_packet;
  keep_alive_packet.keep_alive_id = 33;
  session.send_packet(keep_alive_packet);
}

Player::Player(ClientSession& session, int32_t entity_id, std::string_view username, std::string_view uuid) : entity_id(entity_id), username(username), uuid(uuid), session(session) {
  clientbound::JoinGame join_packet;
  session.send_packet(join_packet);

  clientbound::PlayerAbilities abilities_packet;
  session.send_packet(abilities_packet);

  clientbound::PlayerPositionAndLook pos_packet;
  pos_packet.teleport_id = 1;
  pos_packet.y = 80;
  session.send_packet(pos_packet);
}

void Player::handle_packet(int packet_id, ByteReader &reader) {

}
