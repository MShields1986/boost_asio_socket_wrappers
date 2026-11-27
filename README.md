[![Tests](https://github.com/MShields1986/boost_asio_socket_wrappers/actions/workflows/tests.yml/badge.svg)](https://github.com/MShields1986/boost_asio_socket_wrappers/actions/workflows/tests.yml)

# boost_asio_socket_wrappers
Simple wrapper classes around common Boost ASIO socket interfaces.

# Including in an External Project
Use the inclusions below in your CMakeLists.txt to have CMake fetch and build the library for you. Pin a release, as peak_micropulse_driver and eddyfi_ectane_ros do, so the build cannot change underneath your project.

```cmake
include(FetchContent)
FetchContent_Declare(
  simple_boost_asio_sockets
  GIT_REPOSITORY https://github.com/MShields1986/boost_asio_socket_wrappers
  GIT_TAG        v0.1.0
)
FetchContent_MakeAvailable(simple_boost_asio_sockets)
```

Then link against your intended compilation target.

```cmake
target_link_libraries(${TARGET_NAME} BoostSocketWrappers)

```

# Usage
## TCP Server
```cpp
#include <BoostSocketWrappers/tcp_server_boost.h>

BoostSocketWrappers::TcpServerBoost tcp_server;

size_t buffer_size(256);

tcp_server("192.1.1.10", 1111);
tcp_server.send("command string");
std::vector<unsigned char> response = tcp_server.receive(buffer_size);
```

## TCP Client
### Synchronous
```cpp
#include <BoostSocketWrappers/tcp_client_boost.h>

BoostSocketWrappers::TcpClientBoost tcp_client;

size_t buffer_size(256);

tcp_client.setup("192.1.1.10", 1111);
tcp_client.connect();
tcp_client.send("command string");
std::vector<unsigned char> response = tcp_client.receive(buffer_size);
```

### Asynchronous
```cpp
#include <BoostSocketWrappers/tcp_client_boost.h>

BoostSocketWrappers::TcpClientBoost tcp_client;

tcp_client.setup("192.1.1.10", 1111);
tcp_client.connect();

tcp_client.startIoThread();

tcp_client.send("command string");
tcp_client.asyncReceive(256, [](std::vector<unsigned char> data, boost::system::error_code ec) {
    if (!ec) {
        // Process received data
    }
});

tcp_client.stopIoThread();
```

## UDP Client
```cpp
#include <BoostSocketWrappers/udp_client_boost.h>

BoostSocketWrappers::UdpClientBoost udp_client("192.1.1.10", 1111);

size_t buffer_size(256);

// Blocks until a datagram arrives, truncated to buffer_size bytes
std::optional<std::vector<unsigned char>> datagram = udp_client.receive(buffer_size);
```

`receive` returns `std::nullopt` if `udp_client.cancel()` is called from another thread, so a thread blocked waiting for data can be stopped. If no receive is waiting, the next one returns `std::nullopt` straight away. It throws `boost::system::system_error` on a socket error.

To receive into your own buffer, pass it instead of a size, and the number of bytes received is returned:
```cpp
std::vector<int32_t> samples(64);
std::optional<size_t> bytes = udp_client.receive(boost::asio::buffer(samples));
```

# Tests
The tests use GoogleTest (`libgtest-dev` on Ubuntu), and GitHub Actions runs them on every push on Ubuntu 20.04 to 26.04, and under the address, undefined behaviour and thread sanitizers. To run them locally:
```bash
cmake -B build -DBUILD_BoostSocketWrappers_TESTS=ON
cmake --build build
cd build && ctest --output-on-failure
```
Add `-DCMAKE_CXX_FLAGS=-fsanitize=thread` to the first command to run them under a sanitizer.
