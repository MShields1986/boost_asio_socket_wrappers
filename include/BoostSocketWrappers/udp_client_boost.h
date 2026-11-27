#pragma once

#include <atomic>
#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include <boost/asio.hpp>

//using namespace boost::asio;
//using ip::udp;


namespace BoostSocketWrappers {

class UdpClientBoost {
public:
    UdpClientBoost(const std::string& ip_address, const int& port);
    ~UdpClientBoost();

    // Blocks until a datagram arrives and returns it, truncated to size bytes. Returns std::nullopt instead if
    // cancel() is called. Throws boost::system::system_error on a socket error. Only one thread may receive at a time.
    std::optional<std::vector<unsigned char>>   receive(const size_t& size);
    // As above, but receives the datagram into buffer and returns the number of bytes received
    std::optional<size_t>                       receive(const boost::asio::mutable_buffer& buffer);

    // Makes the receive waiting in another thread return std::nullopt, or the next receive if none is waiting.
    // Can be called from any thread.
    void                                        cancel();

    //void                               send(const std::string& message);

private:
    std::string                        ip_address_;
    int                                port_;

    boost::asio::io_context            io_context_;
    boost::asio::ip::udp::endpoint     remote_endpoint_;

    std::atomic<bool>                  cancelled_;

public:
    boost::asio::ip::udp::socket       socket_;
};

} // namespace BoostSocketWrappers
