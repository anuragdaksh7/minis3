#pragma once
#include <bucket.hpp>
#include <string>

class Object {
	private:
		std::string storageLocation;
	public:
		Bucket bucket;
		std::string key;
		std::string etag;
		long long int size;
		std::string contentType;
		std::string contentEncoding;
		std::string contentLanguage;
		std::string contentDisposition;

		Object(std::string storageLocation);
		void putObject();
		void getObject();
		void headObject(); // metadata only
		void deleteObject();
		void CopyObject();
		void DeleteObject();
}

