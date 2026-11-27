#include "BoostSocketWrappers/udp_client_boost.h"



namespace BoostSocketWrappers {

UdpClientBoost::UdpClientBoost(const std::string& ip_address, const int& port)
     : ip_address_(ip_address),
       port_(port),
       io_context_(),
       cancelled_(false),
       socket_(io_context_, {boost::asio::ip::udp::v4(), (short unsigned int)port_})
{
}


UdpClientBoost::~UdpClientBoost() {
    socket_.close();
}


std::optional<std::vector<unsigned char>> UdpClientBoost::receive(const size_t& size) {
    std::vector<unsigned char> data(size);

    const std::optional<size_t> n = receive(boost::asio::buffer(data));

    if (!n) {
        return std::nullopt;
    }

    data.resize(*n);
    return data;
}


std::optional<size_t> UdpClientBoost::receive(const boost::asio::mutable_buffer& buffer) {
    boost::system::error_code error;
    size_t n = 0;

    // The receive is asynchronous so that cancel() can abort it, and the io_context runs here until it completes
    if (!cancelled_) {
        socket_.async_receive_from(buffer, remote_endpoint_,
            [&error, &n](const boost::system::error_code& ec, size_t bytes) {
                error = ec;
                n = bytes;
            });

        io_context_.restart();
        io_context_.run();
    }

    // Checked after the receive too, as a datagram can arrive just before the cancel() is run
    if (cancelled_.exchange(false)) {
        return std::nullopt;
    }

    if (error) {
        throw boost::system::system_error(error, "UdpClientBoost : Read error");
    }

    return n;
}


void UdpClientBoost::cancel() {
    cancelled_ = true;

    // Asio sockets are not thread safe, so the socket is cancelled by the thread receiving, which runs this while it
    // waits. A cancel() whose receive has already returned finds cancelled_ cleared, so it does not abort the next one.
    boost::asio::post(io_context_, [this]() {
        if (cancelled_) {
            socket_.cancel();
        }
    });
}

/*
void UdpClientBoost::send(const std::string& message) {
  const std::string msg = message;
  boost::asio::write(socket_, boost::asio::buffer(msg));
}
*/

} // namespace BoostSocketWrappers
