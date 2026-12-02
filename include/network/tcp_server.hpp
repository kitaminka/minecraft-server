#pragma once
#include <cstdint>
#include <memory>
#include <netinet/in.h>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <span>

#include "io/epoll.hpp"
#include "io/unique_fd.hpp"
#include "network/tcp_connection.hpp"

struct TcpServerCallbacks {
  std::function<void(TcpConnection& connection)> on_connect;
  std::function<int(int fd, std::span<const uint8_t> data)> on_data;
  std::function<void(int fd)> on_disconnect;
};

class TcpServer : public IEpollHandler {
public:
  TcpServer(Epoll& epoll, int port, TcpServerCallbacks callbacks);
  ~TcpServer();

  void start();
  void stop();

  void on_read() override;
  void disconnect(int fd);

  int handle_data(int fd, std::span<const uint8_t> data);

private:
  static constexpr int LISTEN_QUEUE_SIZE = 128;

  int port{0};

  Epoll& epoll;

  UniqueFd socket_ufd;
  sockaddr_in server_address{};

  TcpServerCallbacks callbacks;

  std::unordered_map<int, std::unique_ptr<TcpConnection>> connections;

  std::unordered_set<int> pending_disconnect;

  void initialize_socket();
  void accept_connections();
  void process_disconnected();
};
