#pragma once

#include <string>

namespace pqxx { class connection; }

enum class BucketResult {
	SUCCESS,
	ALREADY_EXISTS,
	INVALID_NAME,
	NOT_EMPTY,
	STORAGE_ERROR,
	FORBIDDEN,
	DOES_NOT_EXIST
};

class Bucket {
	private:
		std::string storageLocation;
		pqxx::connection& db;
	public:
		Bucket(std::string storageLocation, pqxx::connection& db);

		std::string listBucket();
		BucketResult createBucket(std::string location);
		BucketResult deleteBucket(std::string location);
		BucketResult headBucket(std::string location);
		void getBucketRegion();
		std::string listObjectsV2(std::string location); // v2
		void listObjects(); // legecy
		std::string getStorageLocation() const;
};
