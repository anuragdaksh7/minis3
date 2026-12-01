#include "server/HTTPServer.hpp"

#include <boost/beast.hpp>

#include <iostream>
#include <string>

namespace beast = boost::beast;
namespace http = beast::http;

HTTPServer::HTTPServer(
		const std::string& address,
		unsigned short port
		)
	:acceptor (
			ioc,
			tcp::endpoint(
				net::ip::make_address(address),
				port
				)) {
	}

void HTTPServer::run() {
	std::cout << "Server listening on port " << acceptor.local_endpoint().port() << std::endl;

	while (true) {
		tcp::socket socket(ioc);

		boost::system::error_code ec;

		acceptor.accept(socket, ec);

		if (ec) {
			std::cerr << "Accept error: "
				<< ec.message() << std::endl;
			continue;
		}

		handleConnection(std::move(socket));
	}
}
