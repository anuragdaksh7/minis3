#pragma once

#include <string>

enum class BucketResult {
	SUCCESS,
	ALREADY_EXISTS,
	INVALID_NAME,
	NOT_EMPTY,
	STORAGE_ERROR
};

class Bucket {
	private:
		std::string storageLocation;
	public:
		Bucket(std::string storageLocation);

		std::string listBucket();
		BucketResult createBucket(std::string location);
		BucketResult deleteBucket(std::string location);
		void headBucket();
		void getBucketRegion();
		void listObjectsV2(); // v2
		void listObjects(); // legecy
};
