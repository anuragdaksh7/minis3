#include "server/HTTPServer.hpp"

#include <pqxx/pqxx>

#include <cstdlib>
#include <iostream>

int main() {
	try {
		const char* databaseUrl = std::getenv("MINIS3_DATABASE_URL");
		pqxx::connection db(databaseUrl ? databaseUrl : "postgresql://minis3:minis3@localhost:5432/minis3");

		HTTPServer server("127.0.0.1", 8080, db);
		server.run();
	} catch (const std::exception& e) {
		std::cerr << "Server error: " << e.what() << std::endl;

		return 1;
	}

	return 0;
}
