#include "bucket.hpp"

#include <filesystem>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <iostream>
#include <utility>
#include <regex>

namespace fs = std::filesystem;

Bucket::Bucket(std::string storageLocation)
	: storageLocation(std::move(storageLocation)) {
	}

std::string xmlEscape(const std::string& value) {
	std::string result;
    	for (char c : value) {
    	    	if (c == '&') result += "&amp;";
		else if (c == '<') result += "&lt;";
        	else if (c == '>') result += "&gt;";
        	else if (c == '"') result += "&quot;";
        	else if (c == '\'') result += "&apos;";
        	else result += c;
    	}
    	return result;
}

bool isValidBucketName(const std::string& name) {
	if (name.size() < 3 || name.size() > 63) {
		return false;
	}

	static const std::regex pattern(
			R"(^[a-z0-9][a-z0-9.-]{1,61}[a-z0-9]$)"
			);

	return std::regex_match(name, pattern);
}

std::string Bucket::listBucket() {
	std::ostringstream xml;

	xml << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
	xml << "<ListAllMyBucketsResult "
	        << "xmlns=\"http://s3.amazonaws.com/doc/2006-03-01/\">\n";

    
	xml << "  <Owner>\n";
	xml << "    <ID>minis3-owner</ID>\n";
	xml << "    <DisplayName>MiniS3</DisplayName>\n";    
	xml << "  </Owner>\n";

	xml << "  <Buckets>\n";

	if (fs::exists(storageLocation) && fs::is_directory(storageLocation)) {
		for (const auto& entry : fs::directory_iterator(storageLocation)) {
			if (!entry.is_directory()) continue;

			auto fileTime = fs::last_write_time(entry);

			auto systemTime = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
						fileTime - fs::file_time_type::clock::now() + std::chrono::system_clock::now()
					);

			std::time_t time = std::chrono::system_clock::to_time_t(systemTime);

			std::tm* utc = std::gmtime(&time);

			std::ostringstream date;
			date << std::put_time(utc, "%Y-%m-%dT%H:%M:%S") << ".000Z";

			xml << "    <Bucket>\n";
			xml << "      <Name>"
				<< xmlEscape(entry.path().filename().string())
				<< "</Name>\n";
			xml << "      <CreationDate>"
				<< date.str()
				<< "</CreationDate>\n";
			xml << "    </Bucket>\n";
		}
	}

	xml << "  </Buckets>\n";
	xml << "</ListAllMyBucketsResult>";

	return xml.str();
}

BucketResult Bucket::createBucket(std::string location) {
	if (!isValidBucketName(location)) {
		return BucketResult::INVALID_NAME;
	}

	std::string path = storageLocation + "/" + location;
	if (fs::exists(path) && fs::is_directory(path)) {
		return BucketResult::ALREADY_EXISTS;
	}

	if (fs::create_directory(path)) {
		return BucketResult::SUCCESS;
	}

	return BucketResult::STORAGE_ERROR;
}

BucketResult Bucket::deleteBucket(std::string location) {
	if (!isValidBucketName(location)) {
		return BucketResult::INVALID_NAME;
	}

	std::string path = storageLocation + "/" + location;
	if (!fs::exists(path) || !fs::is_directory(path)) {
		return BucketResult::STORAGE_ERROR;
	}

	if (!fs::is_empty(path)) {
		return BucketResult::NOT_EMPTY;
	}

	if (fs::remove(path))
		return BucketResult::SUCCESS;

	return BucketResult::STORAGE_ERROR;
}

BucketResult Bucket::headBucket(std::string location) {
	if (!isValidBucketName(location)) {
		return BucketResult::INVALID_NAME;
	}

	std::string path = storageLocation + "/" + location;
	if (!fs::exists(path) || !fs::is_directory(path)) {
		return BucketResult::DOES_NOT_EXIST;
	}

	// TODO: add auth check for access

	return BucketResult::SUCCESS;
}

