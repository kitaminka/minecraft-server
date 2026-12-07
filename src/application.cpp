#include "application.hpp"
#include "game/game_server.hpp"
#include "io/signal_handler.hpp"
#include "network/tcp_connection.hpp"
#include "network/tcp_server.hpp"
#include "protocol/client_session.hpp"

Application::Application() : epoll(), signal_handler(epoll), game_server(epoll), tcp_server(epoll, 25565, create_tcp_server_callbacks()) {}

void Application::start() {
  tcp_server.start();
  epoll.start_loop();
}

TcpServer::Callbacks Application::create_tcp_server_callbacks() {
  return {
      .on_connect =
          [this](TcpConnection& connection) { sessions.try_emplace(connection.ufd.get_fd(), connection, client_session_callbacks); },
      .on_data =
          [this](int fd, std::span<const uint8_t> data) {
            auto it = sessions.find(fd);
            return it != sessions.end() ? it->second.on_data(data) : 0;
          },
      .on_disconnect =
          [this](int fd) {
            game_server.remove_player(fd);
            sessions.erase(fd);
          },
  };
}

ClientSession::Callbacks Application::create_client_session_callbacks() {
  return {.on_status_request = [this]() { return game_server.get_status_json(); },
          .on_login = [this](ClientSession& session, std::string_view username,
                             std::string_view uuid) { game_server.add_player(session, username, uuid); },
          .on_play_packet = [this](int fd, int packet_id, ByteReader& reader) { game_server.player_handle_packet(fd, packet_id, reader); }};
}
