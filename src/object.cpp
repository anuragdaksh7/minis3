#include "object.hpp"

#include <filesystem>
#include <pqxx/pqxx>
#include <string>
#include <iomanip>
#include <sstream>
#include <vector>
#include <iostream>
#include <openssl/evp.h>
#include <fstream>

namespace fs = std::filesystem;

Object::Object(pqxx::connection &db)
    : db(db), bucket("X:/local-aws/s3", db)
{
}

std::string generateMD5(const std::string &data)
{
    EVP_MD_CTX *context = EVP_MD_CTX_new();
    const EVP_MD *md = EVP_md5();
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hashLen = 0;

    EVP_DigestInit_ex(context, md, nullptr);
    EVP_DigestUpdate(context, data.c_str(), data.size());
    EVP_DigestFinal_ex(context, hash, &hashLen);
    EVP_MD_CTX_free(context);

    std::ostringstream oss;
    for (unsigned int i = 0; i < hashLen; ++i)
    {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return oss.str();
}

ObjectResult Object::putObject(const std::string &bucket, const std::string &object, const std::string &payload)
{
    etag = generateMD5(payload);
    size = payload.size();

    try
    {
        pqxx::work tx(db);

        if (!tx.query_value<bool>(
                "SELECT EXISTS (SELECT 1 FROM bucket WHERE name = $1)",
                pqxx::params{bucket}))
        {
            throw std::runtime_error("Bucket does not exist");
        }

        tx.exec(
            "INSERT INTO object (bucket_id, key, etag, size) "
            "VALUES ((SELECT id FROM bucket WHERE name = $1), $2, $3, $4) "
            "ON CONFLICT (bucket_id, key) DO UPDATE SET etag = EXCLUDED.etag, size = EXCLUDED.size",
            pqxx::params{bucket, object, etag, size});

        std::string filePath = this->bucket.getStorageLocation() + "/" + bucket + "/" + object;
        std::ofstream outFile(filePath, std::ios::binary);
        outFile.write(payload.data(), payload.size());
        outFile.close();

        tx.commit();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error putting object: " << e.what() << std::endl;
        return ObjectResult::STORAGE_ERROR;
    }

    return ObjectResult::SUCCESS;
}

std::string Object::getObject(const std::string& bucket, const std::string& object) {
    long long int size = 0;

    try {
        pqxx::work tx(db);

        if (!tx.query_value<bool>(
                "SELECT EXISTS (SELECT 1 FROM bucket WHERE name = $1)",
                pqxx::params{bucket})) {
            throw std::runtime_error("Bucket does not exist");
        }

        size = tx.query_value<long long int>(
            "SELECT size FROM object WHERE bucket_id = (SELECT id FROM bucket WHERE name = $1) AND key = $2",
            pqxx::params{bucket, object});
        tx.commit();
    } catch (const std::exception& e) {
        std::cerr << "Error getting object: " << e.what() << std::endl;
        return "";
    }

    std::string filePath = this->bucket.getStorageLocation() + "/" + bucket + "/" + object;

    return filePath;
}