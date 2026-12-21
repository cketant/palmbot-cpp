#include <gtest/gtest.h>

#include <chrono>
#include <csignal>
#include <unistd.h>

#include "lib/shutdown.h"

// Shutdown state is process-wide and cannot be reset, so the signal test comes last:
// ctest runs each test in its own process, and a plain PalmTest run goes in file order

TEST(ShutdownTests, sleepForRunsFullDurationWithoutSignal) {
  Shutdown::install();
  const auto start = std::chrono::steady_clock::now();
  EXPECT_TRUE(Shutdown::sleepFor(std::chrono::milliseconds(50)));
  EXPECT_GE(std::chrono::steady_clock::now() - start, std::chrono::milliseconds(50));
  EXPECT_FALSE(Shutdown::requested());
}

TEST(ShutdownTests, signalRequestsStopAndWakesSleep) {
  Shutdown::install();
  ASSERT_FALSE(Shutdown::requested());

  // Process-directed, as Ctrl+C is, so the watcher thread receives it
  ASSERT_EQ(kill(getpid(), SIGTERM), 0);

  const auto start = std::chrono::steady_clock::now();
  EXPECT_FALSE(Shutdown::sleepFor(std::chrono::seconds(5)));
  EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::seconds(1));
  EXPECT_TRUE(Shutdown::requested());
  EXPECT_TRUE(Shutdown::token().stop_requested());
}
