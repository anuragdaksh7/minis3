#pragma once

#include <boost/asio.hpp>
#include <string>

namespace net = boost::asio;
using tcp = net::ip::tcp;

class HTTPServer {
	private:
		net::io_context ioc;
		tcp::acceptor acceptor;

		void handleConnection(tcp::socket socket);

	public:
		HTTPServer(const std::string& address, unsigned short port);

		void run();
};

