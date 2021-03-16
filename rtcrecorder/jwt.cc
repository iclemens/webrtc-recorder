#include "jwt.hh"

#include "rtc_base/third_party/base64/base64.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

static const std::string base64_chars = 
             "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
             "abcdefghijklmnopqrstuvwxyz"
             "0123456789+/";


void throwOpenSSLError(std::string function)
{
    char buffer[256];
    unsigned long err = ERR_get_error();

    std::cerr << "Got error code: " << err << ": " << function << std::endl;

    ERR_error_string_n(err, buffer, 256);

    throw std::runtime_error(std::string(buffer));
}


class EVPPublicKey
{
  private:
    EVP_PKEY* key = NULL;

    void freeKey()
    {
        if(key != NULL) {
            EVP_PKEY_free(key);
            key = NULL;
        }
    }

  public:
    EVPPublicKey(std::string keyString)
    {
        BIO* bio = NULL;
        bio = BIO_new_mem_buf((void *) keyString.c_str(), keyString.size());
        BIO_set_mem_eof_return(bio, 0);

        if(bio == NULL) {
            freeKey();
            throwOpenSSLError("BIO_new_mem_buf");
        }
        
        key = PEM_read_bio_PUBKEY(bio, NULL, NULL, NULL);
        BIO_free_all(bio);
    }

    ~EVPPublicKey()
    {
        freeKey();
    }

    EVP_PKEY* getKey()
    {
        return key;
    }
};


size_t base64Decode(std::string value, unsigned char* buffer, size_t len)
{
    std::replace(value.begin(), value.end(), '-', '+');
    std::replace(value.begin(), value.end(), '_', '/');
 
    std::vector<char> result;
    size_t data_used;

    rtc::Base64 base64;
    if(!base64.Decode(value, 
        rtc::Base64::DecodeOption::DO_PARSE_STRICT |
        rtc::Base64::DecodeOption::DO_PAD_ANY |
        rtc::Base64::DecodeOption::DO_TERM_ANY, 
        &result, &data_used))
        throw std::runtime_error("decoding of base64 string failed");

    for(size_t i = 0; i < len; i++)
        buffer[i] = result[i];

    return result.size();
}


std::string base64Decode(std::string const& value)
{
    std::string tmp = value;
    std::replace(tmp.begin(), tmp.end(), '-', '+');
    std::replace(tmp.begin(), tmp.end(), '_', '/');

    rtc::Base64 base64;
    return base64.Decode(tmp, 
        rtc::Base64::DecodeOption::DO_PARSE_STRICT |
        rtc::Base64::DecodeOption::DO_PAD_ANY |
        rtc::Base64::DecodeOption::DO_TERM_ANY);
}


enum JwtAlgorithm
{
    Jwt_Alg_None,
    Jwt_Alg_HS256,
    Jwt_Alg_HS384,
    Jwt_Alg_HS512,
    Jwt_Alg_RS256,
};


struct JwtTokenParts
{
    std::string header;
    std::string payload;
    std::string signature;
};


std::string toLower(std::string mixed)
{
    std::string lower = mixed;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    return lower;
}


bool verifySignature(std::string data, std::string signature, std::string key, std::string method)
{
    int err = 0;
    EVP_PKEY* public_key;
    EVP_MD_CTX* context;
    const EVP_MD* mdtype;

    /* Determine digest type */
    mdtype = EVP_get_digestbyname(method.c_str());

    if(mdtype == NULL)
        throwOpenSSLError("EVP_get_digestbyname");


    /* Load the public key */
    EVPPublicKey publicKey(key);
    public_key = publicKey.getKey();

    if(public_key == NULL)
        throw std::runtime_error("public key is null");


    /* Decode signature */
    std::string sig_decoded = base64Decode(signature);

    /* Verify signature */
    context = EVP_MD_CTX_create();

    if(context == NULL)
        throwOpenSSLError("EVP_MD_CTX_create");

    if(!EVP_DigestVerifyInit(context, NULL, mdtype, NULL, public_key)) {
        EVP_MD_CTX_destroy(context);
        throwOpenSSLError("EVP_VerifyInit");
    }

    if(!EVP_DigestVerifyUpdate(context, data.c_str(), data.size())) {
        EVP_MD_CTX_destroy(context);
        throwOpenSSLError("EVP_VerifyUpdate");
    }

    err = EVP_DigestVerifyFinal(context, (const uint8_t *) sig_decoded.data(), sig_decoded.length());
    EVP_MD_CTX_destroy(context);

    if(err < 0)
        throwOpenSSLError("EVP_VerifyFinal");

    return err == 1;
}


JwtAlgorithm stringToAlgorithm(std::string alg)
{
    alg = toLower(alg);

    if(alg.compare("none") == 0)
        return Jwt_Alg_None;
    if(alg.compare("hs256") == 0)
        return Jwt_Alg_HS256;
    if(alg.compare("hs384") == 0)
        return Jwt_Alg_HS384;
    if(alg.compare("hs512") == 0)
        return Jwt_Alg_HS512;
    if(alg.compare("rs256") == 0)
        return Jwt_Alg_RS256;

    throw new InvalidAlgorithmException();
}


JwtTokenParts splitJwtToken(std::string token)
{
    JwtTokenParts parts;

    size_t split1 = token.find(".");
    if(split1 == std::string::npos)
        throw new InvalidTokenException();
        
    size_t split2 = token.find(".", split1 + 1);
    if(split2 == std::string::npos)
        throw new InvalidTokenException();

    parts.header = token.substr(0, split1);
    parts.payload = token.substr(split1 + 1, split2 - split1 - 1);
    parts.signature = token.substr(split2 + 1);

    return parts;
}


void decodeJwtHeader(JwtTokenParts const& parts, JwtToken& token)
{
    Json::Reader reader;
    
    std::string decoded = base64Decode(parts.header);
    if(!reader.parse(decoded, token.header))
        throw new InvalidTokenException();
}


void decodeJwtPayload(JwtTokenParts const& parts, JwtToken& token)
{
    Json::Reader reader;

    std::string decoded = base64Decode(parts.payload);
    if(!reader.parse(decoded, token.payload))
        throw new InvalidTokenException();
}


JwtToken decodeJwtToken(
    std::string token, 
    std::vector<std::string>& keys,
    std::string method)
{
    JwtTokenParts parts = splitJwtToken(token);
    JwtToken jwtToken;

    decodeJwtHeader(parts, jwtToken);

    JwtAlgorithm alg = stringToAlgorithm(jwtToken.header.get("alg", "").asString());
    std::string typ = jwtToken.header.get("typ", "").asString();

    for(auto key: keys) {
        if(verifySignature(parts.header + "." + parts.payload, parts.signature, key, method)) {
            decodeJwtPayload(parts, jwtToken);
            return jwtToken;
        }
    }

    throw std::runtime_error("token verification failed");
}
