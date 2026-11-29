#pragma once

#include <cstdint>
#include <netinet/in.h>
#include <span>
#include <vector>

#include "io/epoll.hpp"
#include "io/unique_fd.hpp"
#include "protocol/client_session.hpp"

enum class CloseState { Open, AfterWriting, Closed };

class TcpServer;

class TcpConnection : public IEpollHandler {
public:
  UniqueFd ufd;
  sockaddr_in address;

  TcpConnection(int fd, sockaddr_in address, Epoll& epoll, TcpServer& server);

  void on_read() override;
  void on_write() override;

  void send(std::span<const uint8_t> buffer);
  void close(bool after_writing = false);

private:
  static constexpr int READ_CHUNK_SIZE = 4096;
  static constexpr int READ_CLEAR_THRESHOLD = 4096;

  static constexpr int WRITE_CLEAR_THRESHOLD = 4096;

  Epoll& epoll;
  TcpServer& server;

  bool read_incoming();

  ssize_t write_bytes(std::span<const uint8_t> buffer);
  void close_now();

  int read_cursor{0};
  int write_cursor{0};

  std::vector<uint8_t> read_buffer;
  std::vector<uint8_t> write_buffer;

  CloseState close_state{CloseState::Open};

  ClientSession session;
};
