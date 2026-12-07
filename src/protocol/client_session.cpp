#include <cstddef>
#include <cstdint>
#include <exception>
#include <format>
#include <openssl/evp.h>
#include <openssl/md5.h>
#include <span>
#include <string>
#include <string_view>

#include "log/logger.hpp"
#include "network/tcp_connection.hpp"
#include "protocol/byte_reader.hpp"
#include "protocol/client_session.hpp"
#include "protocol/packets/handshaking_packets.hpp"
#include "protocol/packets/login_packets.hpp"
#include "protocol/packets/status_packets.hpp"

ClientSession::ClientSession(TcpConnection& connection, Callbacks callbacks) : connection(connection), callbacks(std::move(callbacks)) {}

int ClientSession::on_data(std::span<const uint8_t> buffer) {
  ByteReader reader(buffer);
  int bytes_consumed = 0;

  while (reader.remaining() > 0) {
    int32_t raw_length = 0;
    try {
      raw_length = reader.read_varint();
    } catch (const std::exception& e) {
      // Not an error usually
      logger::debug("Failed to read packet length: {}", e.what());
      break;
    }

    if (raw_length <= 0) {
      logger::error("Client sent invalid packet length: {}", raw_length);
      connection.close();
      break;
    }

    size_t packet_length = static_cast<size_t>(raw_length);
    if (reader.remaining() < packet_length) {
      logger::debug("Not full packet received");
      break;
    }

    int id_start = reader.get_pos();
    int packet_id = 0;
    try {
      packet_id = reader.read_varint();
    } catch (const std::exception& e) {
      logger::error("Failed to read packet ID: {}", e.what());
      connection.close();
      break;
    }
    logger::debug("Got packet with ID: {}", packet_id);
    size_t id_length = reader.get_pos() - id_start;

    if (id_length > packet_length) {
      logger::error("Received packet length smaller than packet ID");
      connection.close();
      break;
    }

    size_t payload_size = packet_length - id_length;
    auto packet_data = buffer.subspan(reader.get_pos(), payload_size);
    ByteReader data_reader(packet_data);

    try {
      handle_packet_data(packet_id, data_reader);
    } catch (const std::exception& e) {
      logger::error("Failed to handle packet: {} {}", packet_id, e.what());
      connection.close();
      break;
    }

    reader.skip(payload_size);
    bytes_consumed = reader.get_pos();
  }

  return bytes_consumed;
}

void ClientSession::handle_packet_data(int packet_id, ByteReader& reader) {
  switch (state) {
  case State::Handshaking:
    handshaking_handler(packet_id, reader);
    break;
  case State::Status:
    status_handler(packet_id, reader);
    break;
  case State::Login:
    login_handler(packet_id, reader);
    break;
  case State::Play:
    play_handler(packet_id, reader);
    break;
  }
}

void ClientSession::handshaking_handler(int packet_id, ByteReader& reader) {
  switch (packet_id) {
  case serverbound::Intention::ID:
    handle_intention(reader);
    break;
  }
}

void ClientSession::status_handler(int packet_id, ByteReader& reader) {
  switch (packet_id) {
  case serverbound::StatusRequest::ID:
    handle_status_request();
    break;
  case serverbound::PingRequest::ID:
    handle_ping_request(reader);
    break;
  }
}

void ClientSession::login_handler(int packet_id, ByteReader& reader) {
  switch (packet_id) {
  case serverbound::LoginStart::ID:
    handle_login_start(reader);
    break;
  }
}

void ClientSession::play_handler(int packet_id, ByteReader& reader) {
  callbacks.on_play_packet(connection.ufd.get_fd(), packet_id, reader);
}

void ClientSession::handle_intention(ByteReader& reader) {
  serverbound::Intention packet = serverbound::Intention::read(reader);
  logger::debug("Protocol version: {} Server address: {} Port: {}", packet.protocol_version, packet.server_address, packet.server_port);

  switch (packet.intent) {
  case Intent::Status:
    state = State::Status;
    logger::debug("Setting state to Status");
    break;
  case Intent::Login:
    state = State::Login;
    logger::debug("Setting state to Login");
    break;
  }
}

void ClientSession::handle_status_request() {
  std::string status = callbacks.on_status_request();

  clientbound::StatusResponse response_packet = {.json_status = status};

  send_packet(response_packet);
}

void ClientSession::handle_ping_request(ByteReader& reader) {
  serverbound::PingRequest packet = serverbound::PingRequest::read(reader);

  clientbound::PingResponse response_packet = {.timestamp = packet.timestamp};

  send_packet(response_packet);
  connection.close(true);
}

void ClientSession::handle_login_start(ByteReader& reader) {
  serverbound::LoginStart packet = serverbound::LoginStart::read(reader);

  std::string uuid = username_to_uuid(packet.username);

  logger::debug("Connected player: {} {}", packet.username, uuid);

  state = State::Play;

  clientbound::LoginSuccess response_packet = {.uuid = uuid, .username = packet.username};
  send_packet(response_packet);

  callbacks.on_login(*this, packet.username, uuid);
}

void ClientSession::send_raw(std::span<uint8_t> outgoing) { connection.send(outgoing); }

// https://minecraft.wiki/w/UUID#Player_UUID
std::string ClientSession::username_to_uuid(std::string_view username) {
  std::string str = std::format("OfflinePlayer:{}", username);

  unsigned char hash[MD5_DIGEST_LENGTH];

  EVP_Q_digest(NULL, "MD5", NULL, str.c_str(), str.size(), hash, NULL);

  hash[6] = (hash[6] & 0x0F) | 0x30;
  hash[8] = (hash[8] & 0x3F) | 0x80;

  return std::format("{:02x}{:02x}{:02x}{:02x}-"
                     "{:02x}{:02x}-"
                     "{:02x}{:02x}-"
                     "{:02x}{:02x}-"
                     "{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}",
                     hash[0], hash[1], hash[2], hash[3], hash[4], hash[5], hash[6], hash[7], hash[8], hash[9], hash[10], hash[11], hash[12],
                     hash[13], hash[14], hash[15]);
}

int ClientSession::get_fd() { return connection.ufd.get_fd(); }

void ClientSession::close() { connection.close(); }
