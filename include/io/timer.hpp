#pragma once

#include "io/epoll.hpp"
#include "io/epoll_handler.hpp"
#include "io/unique_fd.hpp"

#include <chrono>
#include <functional>

class Timer : public IEpollHandler {
public:
  Timer(Epoll& epoll, std::chrono::milliseconds timeout, std::function<void()> callback);
  ~Timer();
  void on_read();

private:
  UniqueFd timer_ufd;
  Epoll& epoll;
  std::function<void()> callback;
};
