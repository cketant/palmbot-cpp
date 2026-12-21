#include "shutdown.h"

#include <condition_variable>
#include <csignal>
#include <cstdlib>
#include <ctime>
#include <mutex>
#include <thread>
#include <unistd.h>

namespace {
  std::stop_source source;
  std::mutex sleepMutex;
  std::condition_variable_any sleepCv;
  sigset_t signals;
  std::once_flag installed;
  // Declared last so it is destroyed (stopped and joined) first at exit
  std::jthread watcher;

  void watch(std::stop_token st) {
    // Wake every 100 ms so the watcher notices its own stop at program exit
    const timespec timeout {0, 100'000'000};
    while (!st.stop_requested()) {
      const int sig = sigtimedwait(&signals, nullptr, &timeout);
      if (sig <= 0) continue;

      if (!source.stop_requested()) {
        constexpr char msg[] = "\nShutting down (signal again to force exit)\n";
        if (write(STDERR_FILENO, msg, sizeof(msg) - 1) < 0) {}  // best effort
        source.request_stop();
      } else {
        // Second signal: the graceful shutdown is stuck, so exit without cleanup
        std::_Exit(128 + sig);
      }
    }
  }
}

namespace Shutdown {

  void install() {
    std::call_once(installed, [] {
      sigemptyset(&signals);
      sigaddset(&signals, SIGINT);
      sigaddset(&signals, SIGTERM);
      sigaddset(&signals, SIGHUP);
      pthread_sigmask(SIG_BLOCK, &signals, nullptr);
      watcher = std::jthread(watch);
    });
  }

  bool requested() {
    return source.stop_requested();
  }

  std::stop_token token() {
    return source.get_token();
  }

  bool sleepFor(std::chrono::nanoseconds duration) {
    std::unique_lock lock(sleepMutex);
    // The stop_token overload wakes the wait as soon as a stop is requested
    sleepCv.wait_for(lock, source.get_token(), duration, [] { return false; });
    return !source.stop_requested();
  }

}
