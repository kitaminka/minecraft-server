#include "application.hpp"
#include "game/game_server.hpp"
#include "io/signal_handler.hpp"
#include "network/tcp_connection.hpp"
#include "network/tcp_server.hpp"

Application::Application()
    : epoll(), signal_handler(epoll), game_server(epoll),
      tcp_server(epoll, 25565,
                 {
                     .on_connect = [this](TcpConnection& connection) { sessions.try_emplace(connection.ufd.get_fd(), connection); },
                     .on_data =
                         [this](int fd, std::span<const uint8_t> data) {
                           auto it = sessions.find(fd);
                           return it != sessions.end() ? it->second.on_data(data) : 0;
                         },
                     .on_disconnect = [this](int fd) { sessions.erase(fd); },
                 }) {}

void Application::start() {
  tcp_server.start();
  epoll.start_loop();
}
