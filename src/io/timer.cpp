#include "io/timer.hpp"
#include "io/unique_fd.hpp"

#include <chrono>
#include <sys/time.h>
#include <sys/timerfd.h>
#include <system_error>
#include <unistd.h>

Timer::Timer(Epoll& epoll, std::chrono::milliseconds timeout, std::function<void()> callback)
    : epoll(epoll), callback(std::move(callback)) {
  timer_ufd = UniqueFd(timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC));
  if (!timer_ufd.is_active()) {
    throw std::system_error(errno, std::generic_category(), "Failed to create timer");
  }

  auto sec = std::chrono::duration_cast<std::chrono::seconds>(timeout);
  auto nano = std::chrono::duration_cast<std::chrono::nanoseconds>(timeout - sec);

  itimerspec spec;
  spec.it_value = {.tv_sec = sec.count(), .tv_nsec = nano.count()};
  spec.it_interval = {.tv_sec = sec.count(), .tv_nsec = nano.count()};

  if (0 > timerfd_settime(timer_ufd.get_fd(), 0, &spec, nullptr)) {
    throw std::system_error(errno, std::generic_category(), "Failed to set timer value");
  }

  epoll.add(timer_ufd.get_fd(), this);
}

Timer::~Timer() {
  if (timer_ufd.is_active()) {
    epoll.remove(timer_ufd.get_fd());
  }
}

void Timer::on_read() {
  uint64_t value;
  read(timer_ufd.get_fd(), &value, sizeof(value));
  if (callback) {
    callback();
  }
}
