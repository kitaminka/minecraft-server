#include <cerrno>
#include <cstdint>
#include <span>
#include <sys/types.h>
#include <unistd.h>

#include "io/unique_fd.hpp"
#include "log/logger.hpp"
#include "network/tcp_connection.hpp"
#include "network/tcp_server.hpp"
#include "protocol/client_session.hpp"

TcpConnection::TcpConnection(int fd, sockaddr_in address, Epoll& epoll, TcpServer& server)
    : ufd(UniqueFd(fd)), address(address), epoll(epoll), server(server), session(*this) {}

// Returns whether client is disconnected or not
bool TcpConnection::read_incoming() {
  size_t old_size = read_buffer.size();
  read_buffer.resize(old_size + READ_CHUNK_SIZE);
  ssize_t bytes_read = read(ufd.get_fd(), read_buffer.data() + old_size, READ_CHUNK_SIZE);
  logger::debug("Read {} bytes", bytes_read);
  if (bytes_read <= 0) {
    read_buffer.resize(old_size);
  }
  if (bytes_read == 0) {
    return true;
  }
  if (bytes_read == -1) {
    if (errno == EAGAIN) {
      return false;
    }
    return true;
  }

  read_buffer.resize(old_size + bytes_read);

  return false;
}

void TcpConnection::on_read() {
  if (close_state != CloseState::Open)
    return;

  if (read_incoming()) {
    close_now();
    return;
  }

  int consumed_bytes = session.on_data(std::span(read_buffer).subspan(read_cursor));
  read_cursor += consumed_bytes;
  logger::debug("Consumed {} bytes from read buffer, cursor position: {}", consumed_bytes, read_cursor);

  if (read_cursor > READ_CLEAR_THRESHOLD || read_cursor == int(read_buffer.size())) {
    read_buffer.erase(read_buffer.begin(), read_buffer.begin() + read_cursor);
    read_cursor = 0;
    logger::debug("Cleared read buffer");
  }
}

void TcpConnection::on_write() {
  if (close_state == CloseState::Closed)
    return;

  ssize_t bytes_written = write_bytes(std::span(write_buffer).subspan(write_cursor));

  if (bytes_written == -1) {
    if (errno == EAGAIN) {
      return;
    }
    close_now();
    return;
  }

  write_cursor += bytes_written;

  if (write_cursor > WRITE_CLEAR_THRESHOLD || write_cursor == static_cast<int>(write_buffer.size())) {
    write_buffer.erase(write_buffer.begin(), write_buffer.begin() + write_cursor);
    write_cursor = 0;
    logger::debug("Cleared write buffer");
  }

  if (write_buffer.empty() || write_buffer.size() == size_t(write_cursor)) {
    write_buffer.clear();
    epoll.disable_writing_flag(ufd.get_fd(), this);
    if (close_state == CloseState::AfterWriting) {
      close_now();
    }
    return;
  }
}

void TcpConnection::send(std::span<const uint8_t> buffer) {
  if (buffer.empty() || close_state != CloseState::Open) {
    return;
  }

  ssize_t sent = 0;

  if (write_buffer.empty()) {
    sent = write_bytes(buffer);
  }

  if (sent == -1) {
    if (errno == EAGAIN) {
      sent = 0;
    } else {
      close_now();
      return;
    }
  }

  if (sent < ssize_t(buffer.size())) {
    write_buffer.insert(write_buffer.end(), buffer.begin() + sent, buffer.end());
    epoll.enable_writing_flag(ufd.get_fd(), this);
  }
}

ssize_t TcpConnection::write_bytes(std::span<const uint8_t> buffer) { return write(ufd.get_fd(), buffer.data(), buffer.size()); }

void TcpConnection::close_now() {
  if (close_state == CloseState::Closed)
    return;
  server.disconnect(ufd.get_fd());
  close_state = CloseState::Closed;
}

void TcpConnection::close(bool after_writing) {
  if (close_state == CloseState::Closed)
    return;
  if (write_buffer.empty() || !after_writing) {
    close_now();
  } else {
    close_state = CloseState::AfterWriting;
  }
}
