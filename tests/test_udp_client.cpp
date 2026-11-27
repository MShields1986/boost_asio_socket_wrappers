// Tests for UdpClientBoost receiving datagrams, and cancelling a receive from another thread
#include <BoostSocketWrappers/udp_client_boost.h>

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <future>
#include <random>
#include <thread>
#include <vector>

using namespace std::chrono_literals;
using BoostSocketWrappers::UdpClientBoost;

namespace {

// Generous, as the sanitizer builds are slow
constexpr auto kTimeout = 10s;

// Sends datagrams to the client over loopback
class Sender {
public:
    explicit Sender(unsigned short port) : to_(boost::asio::ip::address_v4::loopback(), port) {}

    void send(const void* data, std::size_t size) { socket_.send_to(boost::asio::buffer(data, size), to_); }

private:
    boost::asio::io_context         io_context_;
    boost::asio::ip::udp::socket    socket_{io_context_, boost::asio::ip::udp::v4()};
    boost::asio::ip::udp::endpoint  to_;
};

class UdpClientTest : public ::testing::Test {
protected:
    // Port 0 binds a free port, so the tests cannot clash with anything else on the machine
    UdpClientBoost  client_{"127.0.0.1", 0};
    unsigned short  port_{client_.socket_.local_endpoint().port()};
    Sender          sender_{port_};
};

} // namespace


TEST_F(UdpClientTest, ReturnsDatagramAtTheSizeItArrived) {
    const std::vector<unsigned char> message = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    sender_.send(message.data(), message.size());

    const auto datagram = client_.receive(256);
    ASSERT_TRUE(datagram);
    EXPECT_EQ(*datagram, message);
}


TEST_F(UdpClientTest, ReturnsEmptyDatagramAsData) {
    sender_.send("", 0);

    const auto datagram = client_.receive(256);
    ASSERT_TRUE(datagram);
    EXPECT_TRUE(datagram->empty());
}


TEST_F(UdpClientTest, ReceivesIntoCallersBuffer) {
    const std::int32_t words[8] = {11, 12, 13, 14, 15, 16, 17, 18};
    sender_.send(words, sizeof(words));

    std::vector<std::int32_t> buffer(64, -1);
    const auto bytes = client_.receive(boost::asio::buffer(buffer));
    ASSERT_TRUE(bytes);
    EXPECT_EQ(*bytes, sizeof(words));
    EXPECT_EQ(buffer[0], 11);
    EXPECT_EQ(buffer[7], 18);
    EXPECT_EQ(buffer[8], -1);
}


TEST_F(UdpClientTest, TruncatesDatagramLargerThanSize) {
    const std::vector<unsigned char> message(300, 7);
    sender_.send(message.data(), message.size());

    const auto datagram = client_.receive(256);
    ASSERT_TRUE(datagram);
    EXPECT_EQ(datagram->size(), 256u);
}


TEST_F(UdpClientTest, CancelWakesBlockedReceive) {
    auto receiving = std::async(std::launch::async, [this] { return client_.receive(256); });

    // Long enough for the receive to be waiting
    std::this_thread::sleep_for(200ms);
    client_.cancel();

    const auto status = receiving.wait_for(kTimeout);
    if (status != std::future_status::ready) {
        // Releases the receive, so the test fails rather than hangs
        sender_.send("", 0);
    }
    ASSERT_EQ(status, std::future_status::ready);
    EXPECT_FALSE(receiving.get());
}


TEST_F(UdpClientTest, CancelWithNoReceiveWaitingCancelsOnlyTheNext) {
    client_.cancel();
    EXPECT_FALSE(client_.receive(256));

    // The following receive waits for data, rather than being cancelled too
    auto receiving = std::async(std::launch::async, [this] { return client_.receive(256); });
    std::this_thread::sleep_for(200ms);
    const std::vector<unsigned char> message = {9, 9, 9};
    sender_.send(message.data(), message.size());

    ASSERT_EQ(receiving.wait_for(kTimeout), std::future_status::ready);
    const auto datagram = receiving.get();
    ASSERT_TRUE(datagram);
    EXPECT_EQ(*datagram, message);
}


TEST_F(UdpClientTest, CancelWinsOverDataAlreadyWaiting) {
    const std::vector<unsigned char> message = {9, 9, 9};
    sender_.send(message.data(), message.size());
    client_.cancel();

    EXPECT_FALSE(client_.receive(256));

    // The datagram is left for the following receive
    const auto datagram = client_.receive(256);
    ASSERT_TRUE(datagram);
    EXPECT_EQ(*datagram, message);
}


// Cancels racing a flood of datagrams always stop the receiving loop, and never carry over to a later receive
TEST_F(UdpClientTest, CancelRacingDataNeverHangsOrCarriesOver) {
    std::atomic<bool> flooding{true};
    std::thread flood([this, &flooding] {
        Sender sender(port_);
        const unsigned char message[16] = {};
        while (flooding) {
            sender.send(message, sizeof(message));
        }
    });

    const char* iterations_env = std::getenv("CANCEL_ITERATIONS");
    const int iterations = iterations_env ? std::atoi(iterations_env) : 2000;

    std::mt19937 random(42);
    std::uniform_int_distribution<int> delay_us(0, 300);

    int hangs = 0;
    int stale = 0;
    std::atomic<int> errors{0};

    for (int i = 0; i < iterations; ++i) {
        auto receiving = std::async(std::launch::async, [this, &errors] {
            try {
                while (client_.receive(64)) {}
            } catch (const std::exception&) {
                ++errors;
            }
        });

        std::this_thread::sleep_for(std::chrono::microseconds(delay_us(random)));
        client_.cancel();

        if (receiving.wait_for(kTimeout) != std::future_status::ready) {
            ++hangs;
            // Releases the receive, so the test fails rather than hangs
            client_.cancel();
            break;
        }

        // The flood is still running, so this receive has data and returns it unless a cancel carried over
        if (!client_.receive(64)) {
            ++stale;
        }
    }

    flooding = false;
    flood.join();

    EXPECT_EQ(hangs, 0);
    EXPECT_EQ(stale, 0);
    EXPECT_EQ(errors, 0);
}
