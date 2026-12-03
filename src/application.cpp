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
      .on_connect = [this](TcpConnection& connection) { sessions.try_emplace(connection.ufd.get_fd(), connection, client_session_callbacks); },
      .on_data =
          [this](int fd, std::span<const uint8_t> data) {
            auto it = sessions.find(fd);
            return it != sessions.end() ? it->second.on_data(data) : 0;
          },
      .on_disconnect = [this](int fd) {
        game_server.remove_player(fd);
        sessions.erase(fd);
      },
  };
}

ClientSession::Callbacks Application::create_client_session_callbacks() {
 return {
   .on_status_request = []() {
     const std::string status =
         "{ \"version\": { \"name\": \"1.12.2\", \"protocol\": 340 }, \"players\": { \"max\": 20, \"online\": 1, \"sample\": [ { \"name\": "
         "\"Player\", \"id\": \"4566e69f-c907-48ee-8d71-d7ba5aa00d20\" } ] }, \"description\": { \"text\": \"Hello, world!\" }, \"favicon\": "
         "\"data:image/png;base64,<data>\", \"enforcesSecureChat\": false }";

     return status;
   },
   .on_login = [this](ClientSession& session, std::string_view username, std::string_view uuid) {
     game_server.add_player(session, username, uuid);
   },
   .on_play_packet = [this](int fd, int packet_id, ByteReader& reader) {
     game_server.player_handle_packet(fd, packet_id, reader);
   }
 };
}
