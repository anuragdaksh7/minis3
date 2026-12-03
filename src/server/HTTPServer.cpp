#include "server/HTTPServer.hpp"
#include "bucket.hpp"
#include "object.hpp"

#include <boost/beast.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/asio.hpp>

#include <iostream>
#include <string>
#include <utility>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;

HTTPServer::HTTPServer(
		const std::string& address,
		unsigned short port,
		pqxx::connection& db
		)
	:acceptor (
			ioc,
			tcp::endpoint(
				net::ip::make_address(address),
				port
				)),
	db(db) {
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

void HTTPServer::handleConnection(tcp::socket socket) {
	try {
		beast::tcp_stream stream(std::move(socket));

		beast::flat_buffer buffer;

		http::request<http::string_body> req;

		http::read(stream, buffer, req);

		std::string path(req.target());

		auto queryPos = path.find('?');
		if (queryPos != std::string::npos) {
			path.resize(queryPos);
		}

        	std::cout << "\n--- Incoming HTTP Request ---\n";
		std::cout << "Method: " << req.method_string() << "\n";
        	std::cout << "Target: " << req.target() << "\n";
        	std::cout << "HTTP Version: " << req.version() << "\n";

		http::response<http::string_body> res{
			http::status::ok,
			req.version()
		};

		res.set(http::field::server, "MiniS3");
		res.set(http::field::content_type, "text/plain");

		std::string bucket;
		std::string object;

		if (path.size() > 1) {
			std::string remaining = path.substr(1);

			auto slash = remaining.find('/');

			if (slash == std::string::npos) {
				bucket = remaining;
			} else {
				bucket = remaining.substr(0, slash);
				object = remaining.substr(slash + 1);
			}
		}

		// 1. GET /
		if (req.method() == http::verb::get && path == "/") {
			res.result(http::status::ok);
			// res.body() = "List all buckets";
			Bucket _bucket("X:/local-aws/s3", db);
			res.body() = _bucket.listBucket();
			res.set(http::field::content_type, "application/xml");
		}

		// 2. PUT /bucket
		else if (req.method() == http::verb::put && !bucket.empty() && object.empty()) {
			Bucket _bucket("X:/local-aws/s3", db);
			BucketResult bucketResult = _bucket.createBucket(bucket);

			switch (bucketResult) {
				case BucketResult::SUCCESS:
					res.result(http::status::ok);
					res.set(http::field::location, "/" + bucket);
					res.body().clear();
					res.prepare_payload();
					break;
				case BucketResult::ALREADY_EXISTS:
					res.result(http::status::conflict);
					res.set(http::field::content_type, "application/xml");
					break;
				case BucketResult::INVALID_NAME:
					res.set(http::field::content_type, "application/xml");
					res.result(http::status::bad_request);
					break;
				default:
					res.set(http::field::content_type, "application/xml");
					res.result(http::status::internal_server_error);
			}
		}

		// 3. DELETE /bucket
		else if (req.method() == http::verb::delete_ && !bucket.empty() && object.empty()) {
			Bucket _bucket("X:/local-aws/s3", db);
			BucketResult bucketResult = _bucket.deleteBucket(bucket);

			switch (bucketResult) {
				case BucketResult::SUCCESS:
					res.result(http::status::ok);
					res.body().clear();

					res.prepare_payload();
					break;

				default:
					res.set(http::field::content_type, "application/xml");
					res.result(http::status::internal_server_error);
			}
		}

		// 4. HEAD /bucket
		else if (req.method() == http::verb::head && !bucket.empty() && object.empty()) {
			Bucket _bucket("X:/local-aws/s3", db);
			BucketResult bucketResult = _bucket.headBucket(bucket);

			switch (bucketResult) {
				case BucketResult::SUCCESS:
					res.result(http::status::ok);
					res.body().clear();

					res.prepare_payload();
					break;
				case BucketResult::INVALID_NAME:
					res.result(http::status::bad_request);
					res.body().clear();

					res.prepare_payload();
					break;
				case BucketResult::DOES_NOT_EXIST:
					res.result(http::status::not_found);
					res.body().clear();

					res.prepare_payload();
					break;
				default:
					res.result(http::status::internal_server_error);
			}
		}

		// 5. GET /bucket?list-type=2
		else if (req.method() == http::verb::get && !bucket.empty() && object.empty()) {
			Bucket _bucket("X:/local-aws/s3", db);

			res.result(http::status::ok);
			res.set(http::field::content_type, "application/xml");
			res.body() = _bucket.listObjectsV2(bucket);
		}

		// 4. PUT /bucket/object
		else if (req.method() == http::verb::put && !bucket.empty() && !object.empty()) {
			std::string payload = req.body();

			Object _object(db);
			Bucket _bucket("X:/local-aws/s3", db);

			_object.putObject(bucket, object, payload);


			res.result(http::status::ok);
			res.body() = payload;
		}

		// ... other routes
		
		// * unknown
		else {
			res.result(http::status::not_found);
			res.body() = "Route not found";
		}

		res.keep_alive(req.keep_alive());

		res.prepare_payload();

		http::write(stream, res);

		if (!res.keep_alive()) {
			beast::error_code ec;
			stream.socket().shutdown(tcp::socket::shutdown_send, ec);
		}
	} catch (const boost::system::system_error& e) {
		std::cerr << "Connection error: " << e.what() << std::endl;
	} catch (const std::exception& e) {
		std::cerr << "Unexpected error: " << e.what() << std::endl;
	}
}
