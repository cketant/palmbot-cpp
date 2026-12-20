#include <drivers/ws2812b.h>
#include <fcntl.h>              // open
#include <unistd.h>             // close
#include <sys/ioctl.h>          // ioctl
#include <linux/spi/spidev.h>   // SPI_IOC_* constants, struct spi_ioc_transfer
#include <system_error>
#include <cerrno>

bool WS2812B::configure() {
  uint8_t mode = SPI_MODE_0;
  uint8_t bits = 8;
  uint32_t speed = 6'400'000;

  if (ioctl(fd_, SPI_IOC_WR_MODE, &mode) < 0) return false;
  if (ioctl(fd_, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0) return false;
  if (ioctl(fd_, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0) return false;
  return true;
}

WS2812B::WS2812B(const pins::Gpio& mosi, 
  const char* spiPath) : spiPath_(spiPath), mosiPin_(mosi) {
  fd_ = open(spiPath_, O_WRONLY);
  if (fd_ < 0) {
    throw std::system_error(errno, std::generic_category(), "open");
  }
  configure();
}

bool WS2812B::write(std::span<std::uint8_t> buff) {
  ssize_t numWrites = ::write(fd_, buff.data(), buff.size());
  if (numWrites != buff.size()) {
    return false;
  }
  return true;
}

bool WS2812B::fill(RGB& rgb) {
  // 1 RGB struct belongs to 1 LED Bit in a daisy chain
  // 12 RGB structs fill each of the 12 LED Bits

  // kZero relates to the minimum threshold; represents 0
  // kOne relates to the max threshold; represents 255
  //
  constexpr uint8_t kZero = 0xC0, kOne = 0xF8;
  // kReset in order to establish the cut off from a new color change from
  // another call. Append 0s.
  constexpr size_t kReset = 64;

  std::array<std::uint8_t, (24 * 12)+kReset> buff {};
  size_t idx = 0;
  for (int i=0; i < 12; i++) { // 12 Led lights
    for (uint8_t byte: {rgb.g, rgb.r, rgb.b}) { // Insert G R B
      for (int bit = 7; bit >= 0; bit--) { // 
        buff[idx++] = (byte >> bit) & 1 ? kOne : kZero;
      }
    }
  }
  return write(buff);
}

bool WS2812B::loadingFill(RGB& rgb) {
  // TODO
}

bool WS2812B::show(ColorSignal signal, bool isLoading) {
  RGB f;
  switch (signal) {
  case off:
    f = {0,0,0};
    break;
  case stop:
  case red:
    f = {255,0,0};
    break;
  case blue:
    f = {0, 0, 255};
    break;
  case loading:
  case yellow:
    f = {255, 255, 0};
    break;
  case green:
    f = {0,255,0};
    break;
  default:
    f = {0,0,0};
    break;
  }
  if (isLoading) {
    return loadingFill(f);
  } else {
    return fill(f);
  }
}

bool WS2812B::clear() {
  return show(ColorSignal::off, false);
}

WS2812B::~WS2812B() {
  clear();
  if (fd_ >= 0) {
    close(fd_);
  }
}


