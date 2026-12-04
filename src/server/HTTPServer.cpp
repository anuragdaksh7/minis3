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

template <class Body>
static void send(
		beast::tcp_stream& stream,
		const http::request<http::string_body>& req,
		http::response<Body>& res
		) {
	res.set(http::field::server, "MiniS3");
	res.keep_alive(req.keep_alive());
	res.prepare_payload();

	http::write(stream, res);

	if (!res.keep_alive()) {
		beast::error_code ec;
		stream.socket().shutdown(tcp::socket::shutdown_send, ec);
	}
}

static http::status toStatus(BucketResult result) {
	switch (result) {
		case BucketResult::SUCCESS: return http::status::ok;
		case BucketResult::ALREADY_EXISTS: return http::status::conflict;
		case BucketResult::NOT_EMPTY: return http::status::conflict;
		case BucketResult::INVALID_NAME: return http::status::bad_request;
		case BucketResult::FORBIDDEN: return http::status::forbidden;
		case BucketResult::DOES_NOT_EXIST: return http::status::not_found;
		default: return http::status::internal_server_error;
	}
}

static http::status toStatus(ObjectResult result) {
	switch (result) {
		case ObjectResult::SUCCESS: return http::status::ok;
		case ObjectResult::ALREADY_EXISTS: return http::status::conflict;
		case ObjectResult::INVALID_NAME: return http::status::bad_request;
		case ObjectResult::FORBIDDEN: return http::status::forbidden;
		case ObjectResult::DOES_NOT_EXIST: return http::status::not_found;
		default: return http::status::internal_server_error;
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

		http::response<http::string_body> res{http::status::ok, req.version()};

		// 1. GET /
		if (req.method() == http::verb::get && path == "/") {
			Bucket _bucket("X:/local-aws/s3", db);
			res.set(http::field::content_type, "application/xml");
			res.body() = _bucket.listBucket();
		}

		// 2. PUT /bucket
		else if (req.method() == http::verb::put && !bucket.empty() && object.empty()) {
			Bucket _bucket("X:/local-aws/s3", db);
			BucketResult bucketResult = _bucket.createBucket(bucket);

			res.result(toStatus(bucketResult));
			if (bucketResult == BucketResult::SUCCESS) {
				res.set(http::field::location, "/" + bucket);
			}
		}

		// 3. DELETE /bucket
		else if (req.method() == http::verb::delete_ && !bucket.empty() && object.empty()) {
			Bucket _bucket("X:/local-aws/s3", db);
			BucketResult bucketResult = _bucket.deleteBucket(bucket);

			res.result(bucketResult == BucketResult::SUCCESS
					? http::status::no_content
					: toStatus(bucketResult));
		}

		// 4. HEAD /bucket
		else if (req.method() == http::verb::head && !bucket.empty() && object.empty()) {
			Bucket _bucket("X:/local-aws/s3", db);
			res.result(toStatus(_bucket.headBucket(bucket)));
		}

		// 5. GET /bucket?list-type=2
		else if (req.method() == http::verb::get && !bucket.empty() && object.empty()) {
			Bucket _bucket("X:/local-aws/s3", db);
			res.set(http::field::content_type, "application/xml");
			res.body() = _bucket.listObjectsV2(bucket);
		}

		// 6. PUT /bucket/object
		else if (req.method() == http::verb::put && !bucket.empty() && !object.empty()) {
			Object _object(db);
			ObjectResult objectResult = _object.putObject(bucket, object, req.body());

			res.result(toStatus(objectResult));
			if (objectResult == ObjectResult::SUCCESS) {
				res.set(http::field::etag, "\"" + _object.etag + "\"");
			}
		}

		// 7. GET /bucket/object
		else if (req.method() == http::verb::get && !bucket.empty() && !object.empty()) {
			Object _object(db);
			std::string filePath = _object.getObject(bucket, object);

			if (filePath.empty()) {
				res.result(http::status::not_found);
			} else {
				http::response<http::file_body> fileRes{http::status::ok, req.version()};

				beast::error_code ec;
				fileRes.body().open(filePath.c_str(), beast::file_mode::scan, ec);

				if (!ec) {
					fileRes.set(http::field::content_type, "application/octet-stream");
					fileRes.set(http::field::accept_ranges, "bytes");
					send(stream, req, fileRes);
					return;
				}

				res.result(http::status::internal_server_error);
			}
		}

		// * unknown
		else {
			res.result(http::status::not_found);
			res.body() = "Route not found";
		}

		send(stream, req, res);
	} catch (const boost::system::system_error& e) {
		std::cerr << "Connection error: " << e.what() << std::endl;
	} catch (const std::exception& e) {
		std::cerr << "Unexpected error: " << e.what() << std::endl;
	}
}
