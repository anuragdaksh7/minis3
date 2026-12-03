#pragma once

#include <string>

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
	public:
		Bucket(std::string storageLocation);

		std::string listBucket();
		BucketResult createBucket(std::string location);
		BucketResult deleteBucket(std::string location);
		BucketResult headBucket(std::string location);
		void getBucketRegion();
		std::string listObjectsV2(std::string location); // v2
		void listObjects(); // legecy
};
