// Tests a round trip between TcpServerBoost and TcpClientBoost over loopback
#include <BoostSocketWrappers/tcp_client_boost.h>
#include <BoostSocketWrappers/tcp_server_boost.h>

#include <gtest/gtest.h>

#include <chrono>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;
using BoostSocketWrappers::TcpClientBoost;
using BoostSocketWrappers::TcpServerBoost;

namespace {

constexpr int kPort = 34010;

std::string toString(const std::vector<unsigned char>& data) {
    return std::string(data.begin(), data.end());
}

} // namespace


TEST(TcpTest, ClientAndServerExchangeMessages) {
    // The server's constructor blocks until a client connects
    auto accepting = std::async(std::launch::async, [] {
        return std::make_unique<TcpServerBoost>("127.0.0.1", kPort);
    });

    // Retried until the server is listening
    std::unique_ptr<TcpClientBoost> client;
    const auto deadline = std::chrono::steady_clock::now() + 10s;
    while (!client) {
        auto attempt = std::make_unique<TcpClientBoost>();
        attempt->setup("127.0.0.1", kPort);
        try {
            attempt->connect();
            client = std::move(attempt);
        } catch (const boost::system::system_error&) {
            ASSERT_LT(std::chrono::steady_clock::now(), deadline) << "The server never listened";
            std::this_thread::sleep_for(10ms);
        }
    }

    ASSERT_EQ(accepting.wait_for(10s), std::future_status::ready);
    std::unique_ptr<TcpServerBoost> server = accepting.get();

    client->send("ping");
    EXPECT_EQ(toString(server->receive(4)), "ping");

    server->send("pong");
    EXPECT_EQ(toString(client->receive(4)), "pong");

    // Closed by the client first, so the server's port is not left in TIME_WAIT for the next run
    client.reset();
}
