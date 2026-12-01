#include "server/HTTPServer.hpp"

#include <iostream>

int main() {
	try {
		HTTPServer server("127.0.0.1", 8080);
		server.run();
	} catch (const std::exception& e) {
		std::cerr << "Server error: " << e.what() << std::endl;

		return 1;
	}

	return 0;
}
