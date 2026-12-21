#pragma once

#include <chrono>
#include <stop_token>

/**
 * Graceful shutdown on Ctrl+C (SIGINT), SIGTERM and SIGHUP.
 *
 * The default action for these signals kills the process at once, so no destructor runs
 * and the motor PCA9685 keeps driving the wheels at its last duty. Instead, install()
 * blocks the signals in every thread and a watcher thread waits for them. The first one
 * requests a stop: loops check requested() or use sleepFor(), main returns, and every
 * destructor runs. A second signal exits at once without cleanup, as an escape hatch
 * for a shutdown that hangs.
 *
 * Does not cover SIGKILL or a crash (SIGSEGV, abort): those still skip destructors.
 */
namespace Shutdown {

  /**
   * Call first thing in main, before any thread starts: threads inherit the
   * signal mask, so a thread started earlier could still be killed by Ctrl+C
   */
  void install();

  /**
   * True once a shutdown signal has arrived
   */
  bool requested();

  /**
   * Stop token that fires on a shutdown signal, for std::jthread loops and
   * std::stop_callback
   */
  std::stop_token token();

  /**
   * Sleep for `duration`, waking early on a shutdown signal.
   * Returns true if the full duration passed, false if shutdown was requested
   */
  bool sleepFor(std::chrono::nanoseconds duration);

  /**
   * Exit status for a run stopped by a signal (128 + SIGINT, as shells report it)
   */
  inline constexpr int EXIT_CODE = 130;

}
