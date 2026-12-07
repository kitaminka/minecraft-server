#pragma once

#include "protocol/byte_reader.hpp"
#include "protocol/byte_writer.hpp"
#include "network/tcp_connection.hpp"

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

enum class State { Handshaking, Status, Login, Play };

class ClientSession {
public:
  struct Callbacks {
    // In Status state
    std::function<std::string()> on_status_request;

    // In Play state
    std::function<void(ClientSession& session, std::string_view username, std::string_view uuid)> on_login;
    std::function<void(int fd, int packet_id, ByteReader& reader)> on_play_packet;
  };

  ClientSession(TcpConnection& connection, Callbacks callbacks);

  int on_data(std::span<const uint8_t> buffer);

  int get_fd();

  template <typename ClientBoundPacket> void send_packet(const ClientBoundPacket& packet) {
    std::vector<uint8_t> payload;
    ByteWriter payload_writer(payload);
    payload_writer.write_varint(packet.ID);
    packet.write(payload_writer);

    std::vector<uint8_t> outgoing;
    ByteWriter writer(outgoing);
    writer.write_varint(payload.size());
    outgoing.insert(outgoing.end(), payload.begin(), payload.end());
    send_raw(outgoing);
  }

  void close();
private:
  State state{State::Handshaking};

  TcpConnection& connection;

  Callbacks callbacks;

  void handle_packet_data(int packet_id, ByteReader& reader);

  // By state
  void handshaking_handler(int packet_id, ByteReader& reader);
  void status_handler(int packet_id, ByteReader& reader);
  void login_handler(int packet_id, ByteReader& reader);
  void play_handler(int packet_id, ByteReader& reader);

  // state: Handshaking
  void handle_intention(ByteReader& reader);

  // state: Status
  void handle_status_request();
  void handle_ping_request(ByteReader& reader);

  // state: Login
  void handle_login_start(ByteReader& reader);

  std::string username_to_uuid(std::string_view username);

  void send_raw(std::span<uint8_t> outgoing);
};
