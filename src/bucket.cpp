#include "bucket.hpp"

#include <pqxx/pqxx>

#include <filesystem>
#include <sstream>
#include <utility>
#include <regex>
#include <iostream>

namespace fs = std::filesystem;

Bucket::Bucket(std::string storageLocation, pqxx::connection& db)
	: storageLocation(std::move(storageLocation)), db(db) {
	}

static constexpr const char* ISO_8601 = R"('YYYY-MM-DD"T"HH24:MI:SS.MS"Z"')";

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

	pqxx::read_transaction tx(db);
	for (auto [name, createdAt] : tx.query<std::string, std::string>(
			std::string("SELECT name, to_char(created_at AT TIME ZONE 'UTC', ") + ISO_8601 + ") "
			"FROM bucket ORDER BY name")) {
		xml << "    <Bucket>\n";
		xml << "      <Name>" << xmlEscape(name) << "</Name>\n";
		xml << "      <CreationDate>" << createdAt << "</CreationDate>\n";
		xml << "    </Bucket>\n";
	}

	xml << "  </Buckets>\n";
	xml << "</ListAllMyBucketsResult>";

	return xml.str();
}

BucketResult Bucket::createBucket(std::string location) {
	if (!isValidBucketName(location)) {
		return BucketResult::INVALID_NAME;
	}

	try {
		pqxx::work tx(db);
		auto inserted = tx.exec(
				"INSERT INTO bucket (name) VALUES ($1) ON CONFLICT (name) DO NOTHING RETURNING id",
				pqxx::params{location});
		if (inserted.empty()) {
			return BucketResult::ALREADY_EXISTS;
		}

		std::error_code ec;
		fs::create_directories(storageLocation + "/" + location, ec);
		if (ec) {
			return BucketResult::STORAGE_ERROR;
		}

		tx.commit();
		return BucketResult::SUCCESS;
	} catch (const pqxx::failure&) {
		return BucketResult::STORAGE_ERROR;
	}
}

BucketResult Bucket::deleteBucket(std::string location) {
	if (!isValidBucketName(location)) {
		return BucketResult::INVALID_NAME;
	}

	try {
		pqxx::work tx(db);
		auto bucket = tx.exec(
				"SELECT id FROM bucket WHERE name = $1 FOR UPDATE",
				pqxx::params{location});
		if (bucket.empty()) {
			return BucketResult::DOES_NOT_EXIST;
		}

		auto bucketId = bucket[0][0].as<long long>();
		if (tx.query_value<bool>(
				"SELECT EXISTS (SELECT 1 FROM object WHERE bucket_id = $1)",
				pqxx::params{bucketId})) {
			return BucketResult::NOT_EMPTY;
		}

		tx.exec("DELETE FROM bucket WHERE id = $1", pqxx::params{bucketId});

		std::error_code ec;
		fs::remove(storageLocation + "/" + location, ec);
		if (ec) {
			return BucketResult::STORAGE_ERROR;
		}

		tx.commit();
		return BucketResult::SUCCESS;
	} catch (const pqxx::failure&) {
		return BucketResult::STORAGE_ERROR;
	}
}

BucketResult Bucket::headBucket(std::string location) {
	if (!isValidBucketName(location)) {
		return BucketResult::INVALID_NAME;
	}

	try {
		pqxx::read_transaction tx(db);
		if (!tx.query_value<bool>(
				"SELECT EXISTS (SELECT 1 FROM bucket WHERE name = $1)",
				pqxx::params{location})) {
			return BucketResult::DOES_NOT_EXIST;
		}
	} catch (const pqxx::failure&) {
		return BucketResult::STORAGE_ERROR;
	}

	// TODO: add auth check for access

	return BucketResult::SUCCESS;
}

std::string Bucket::listObjectsV2(std::string location) {
	std::ostringstream contents;
	int keyCount = 0;

	pqxx::read_transaction tx(db);
	for (auto [key, lastModified, etag, size, storageClass] :
			tx.query<std::string, std::string, std::string, long long, std::string>(
				std::string("SELECT o.key, to_char(o.last_modified AT TIME ZONE 'UTC', ") + ISO_8601 + "), "
				"o.etag, o.size, o.storage_class "
				"FROM object o JOIN bucket b ON b.id = o.bucket_id "
				"WHERE b.name = $1 ORDER BY o.key LIMIT 1000",
				pqxx::params{location})) {
		++keyCount;
		contents << "  <Contents>\n";
		contents << "    <Key>" << xmlEscape(key) << "</Key>\n";
		contents << "    <LastModified>" << lastModified << "</LastModified>\n";
		contents << "    <ETag>\"" << xmlEscape(etag) << "\"</ETag>\n";
		contents << "    <Size>" << size << "</Size>\n";
		contents << "    <StorageClass>" << storageClass << "</StorageClass>\n";
		contents << "  </Contents>\n";
		std::cout<<"1";
	}

	std::ostringstream xml;

	xml << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
	xml << "<ListBucketResult xmlns=\"http://s3.amazonaws.com/doc/2006-03-01/\">\n";
	xml << "  <Name>" << xmlEscape(location) << "</Name>\n";
	xml << "  <Prefix></Prefix>\n";
	xml << "  <KeyCount>" << keyCount << "</KeyCount>\n";
	xml << "  <MaxKeys>1000</MaxKeys>\n";
	xml << "  <IsTruncated>false</IsTruncated>\n";
	xml << contents.str();
	xml << "</ListBucketResult>";

	return xml.str();
}

std::string Bucket::getStorageLocation() const {
	return storageLocation;
}
