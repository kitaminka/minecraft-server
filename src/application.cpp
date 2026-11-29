#include "application.hpp"
#include "game/game_server.hpp"
#include "io/signal_handler.hpp"
#include "network/tcp_server.hpp"

Application::Application() : epoll(), signal_handler(epoll), game_server(epoll), tcp_server(epoll, 25565) {}

void Application::start() {
  tcp_server.start();
  epoll.start_loop();
}
