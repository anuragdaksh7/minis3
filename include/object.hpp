#pragma once
#include <bucket.hpp>
#include <string>

enum class ObjectResult {
	SUCCESS,
	ALREADY_EXISTS,
	INVALID_NAME,
	NOT_EMPTY,
	STORAGE_ERROR,
	FORBIDDEN,
	DOES_NOT_EXIST
};



class Object {
	private:
		pqxx::connection& db;
	public:
		Bucket bucket;
		std::string key;
		std::string etag;
		long long int size;
		std::string contentType;
		std::string contentEncoding;
		std::string contentLanguage;
		std::string contentDisposition;

		Object(pqxx::connection& db);
		ObjectResult putObject(const std::string& bucket, const std::string& object, const std::string& payload);
		std::string getObject(const std::string& bucket, const std::string& object);
		void headObject(); // metadata only
		void deleteObject();
		void CopyObject();
		void DeleteObject();
};

