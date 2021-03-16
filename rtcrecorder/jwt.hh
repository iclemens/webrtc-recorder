#ifndef __JWT_H__
#define __JWT_H__
#pragma once

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/buffer.h>
#include <openssl/err.h>
#include <openssl/pem.h>

#include <string>

#include "third_party/jsoncpp/source/include/json/json.h"

class InvalidTokenException : public std::exception {};
class InvalidAlgorithmException: public std::exception {};

struct JwtToken
{
    Json::Value header;
    Json::Value payload;
};


JwtToken decodeJwtToken(
    std::string token, 
    std::vector<std::string>& key,
    std::string method);

#endif
