#include <cerrno>
#include <memory>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "io/unique_fd.hpp"
#include "log/logger.hpp"
#include "network/tcp_connection.hpp"
#include "network/tcp_server.hpp"

TcpServer::TcpServer(Epoll& epoll, int port, TcpServerCallbacks callbacks) : port(port), epoll(epoll), callbacks(std::move(callbacks)) {}

TcpServer::~TcpServer() { stop(); }

void TcpServer::start() {
  logger::info("Starting server on port {}", port);

  initialize_socket();
  epoll.add(socket_ufd.get_fd(), this);
  epoll.set_post_process_callback([this]() { process_disconnected(); });
}

void TcpServer::stop() {
  if (callbacks.on_disconnect) {
    for (const auto& [fd, conn] : connections) {
      callbacks.on_disconnect(fd);
    }
  }
  pending_disconnect.clear();
  connections.clear();
  epoll.set_post_process_callback(nullptr);
  if (socket_ufd.is_active()) {
    epoll.remove(socket_ufd.get_fd());
    socket_ufd.reset();
  }
}

void TcpServer::initialize_socket() {
  socket_ufd = UniqueFd(socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0));
  if (!socket_ufd.is_active()) {
    throw std::system_error(errno, std::generic_category(), "Creating socket failed");
  }

  int opt = 1;
  if (setsockopt(socket_ufd.get_fd(), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    throw std::system_error(errno, std::generic_category(), "setsockopt failed");
  }
  server_address.sin_family = AF_INET;
  server_address.sin_addr.s_addr = INADDR_ANY;
  server_address.sin_port = htons(port);
  socklen_t server_addr_len = sizeof(server_address);
  if (bind(socket_ufd.get_fd(), reinterpret_cast<sockaddr*>(&server_address), server_addr_len) < 0) {
    throw std::system_error(errno, std::generic_category(), "bind failed");
  }
  if (listen(socket_ufd.get_fd(), LISTEN_QUEUE_SIZE) < 0) {
    throw std::system_error(errno, std::generic_category(), "listen failed");
  }
}

void TcpServer::accept_connections() {
  bool accepting = true;
  while (accepting) {
    sockaddr_in conn_addr;
    socklen_t conn_addr_len = sizeof(conn_addr);
    int conn_fd = accept4(socket_ufd.get_fd(), reinterpret_cast<sockaddr*>(&conn_addr), &conn_addr_len, SOCK_NONBLOCK | SOCK_CLOEXEC);

    if (conn_fd < 0) {
      accepting = false;
    } else {
      connections[conn_fd] = std::make_unique<TcpConnection>(conn_fd, conn_addr, epoll, *this);

      // TODO: add error handling
      TcpConnection* conn = connections[conn_fd].get();
      epoll.add(conn->ufd.get_fd(), conn);

      if (callbacks.on_connect) {
        callbacks.on_connect(*conn);
      }

      logger::info("Added connection: {}", conn->ufd.get_fd());
    }
  }
}

void TcpServer::disconnect(int fd) { pending_disconnect.insert(fd); }

void TcpServer::on_read() { accept_connections(); }

void TcpServer::process_disconnected() {
  for (int fd : pending_disconnect) {
    epoll.remove(fd);
    if (callbacks.on_disconnect) {
      callbacks.on_disconnect(fd);
    }
    connections.erase(fd);
    logger::info("Removed connection: {}", fd);
  }
  pending_disconnect.clear();
}

int TcpServer::handle_data(int fd, std::span<const uint8_t> data) {
  if (callbacks.on_data) {
    return callbacks.on_data(fd, data);
  }
  return 0;
}
