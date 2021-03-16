#include <sys/statvfs.h>
#include <sys/types.h>
#include <sys/sysinfo.h>
#include <dirent.h>
#include <ifaddrs.h>

#include <netinet/in.h>
#include <netinet/ip.h>
#include <arpa/inet.h>

#include <string>
#include <cstring>

#include "third_party/jsoncpp/source/include/json/json.h"

#include "ping.hh"
#include "time.hh"
#include "util.hh"

#include "version.hh"

/**
 * Returns the number of bytes available in a specific directory.
 */
long long getAvailableDiskSpace(std::string directory)
{
    struct statvfs buffer;
    int result = statvfs(directory.c_str(), &buffer);

    if(result != 0) {
        return -1;
    }

    return buffer.f_bsize * buffer.f_bfree;
}

Json::Value getNamesOfBufferedSessions(std::string directory, int &count) {
    std::vector<std::string> buckets = listDir(directory, filter::directories);

    count = 0;

    Json::Value bucketsJson;
    for(const auto& bucket: buckets) {
        std::vector<std::string> keys = listFilesRecursively(directory + "/" + bucket);

        bucketsJson[bucket] = Json::Value(Json::arrayValue);
        for(const auto& key: keys) {
            count += 1;
            bucketsJson[bucket].append(key);
        }
    }

    return bucketsJson;
}

/**
 * Retuns the number of sessions currently buffered.
 */
long getNumberOfBufferedSessions(std::string directory)
{
    DIR *dp = opendir(directory.c_str());

    if (dp != NULL) {
        int count = 0;
        while(struct dirent *ep = readdir(dp)) {           
            if(ep->d_name[0] == '.')
                continue;

            count++;
        }

        closedir(dp);

        return count;
    } else {
        return -1;
    }
}

uint64_t getTotalMemory()
{
    struct sysinfo info;
    sysinfo(&info);

    return info.mem_unit * info.totalram;
}

long long getFreeMemory()
{
    struct sysinfo info;
    sysinfo(&info);

    return info.mem_unit * info.freeram;
}

std::string getIPAddress(std::string interface)
{
    std::string ipAddress = "";

    struct ifaddrs *interfaces = NULL;
    struct ifaddrs *temp_addr = NULL;

    // Retrieve the current interfaces - returns 0 on success
    int success = getifaddrs(&interfaces);

    if (success == 0) {
        // Loop through linked list of interfaces
        temp_addr = interfaces;
        while(temp_addr != NULL) {
            if(temp_addr->ifa_addr->sa_family == AF_INET) {
                // Check if interface is en0 which is the wifi connection on the iPhone
                if(strcmp(temp_addr->ifa_name, interface.c_str()) == 0){
                    ipAddress=inet_ntoa(((struct sockaddr_in*)temp_addr->ifa_addr)->sin_addr);
                }
            }

            temp_addr = temp_addr->ifa_next;
        }
    }

    // Free memory
    freeifaddrs(interfaces);
    return ipAddress;
}

PingHandler::PingHandler(
    std::shared_ptr<ConnectionManager> connectionManager,
    std::shared_ptr<MQResponseHandler> responseHandler,
    std::string dataDirectory)
{
    _connectionManager = connectionManager;
    _dataDirectory = dataDirectory;
    _responseHandler = responseHandler;

    _timeStarted = (uint64_t) get_timestamp();

    _address = getIPAddress("eth0");
}

void PingHandler::handlePing(long long requestTimestamp)
{
    int datasetsBuffered = 0;

    Json::Value status;
    status["type"] = "status";
    status["version"] = RECORDER_VERSION;
    status["address"] = _address;
    status["timeStarted"] = _timeStarted;
    status["timestamp"] = (uint64_t) get_timestamp();
    
    if(requestTimestamp > 0) {
        status["responseTo"] = (uint64_t) requestTimestamp;
    }

    status["sessionsActive"] = _connectionManager->count();
    status["datasetsBufferedNames"] = getNamesOfBufferedSessions(_dataDirectory, datasetsBuffered);
    status["datasetsBuffered"] = datasetsBuffered;
    status["megabytesFreeDisk"] = getAvailableDiskSpace(_dataDirectory) / 1048576.0;

    status["megabytesFreeMemory"] = getFreeMemory() / 1048576.0;
    status["megabytesTotalMemory"] = getTotalMemory() / 1048576.0;

    // Sessions
    status["sessions"] = _connectionManager->get_status();

    if(_responseHandler) {
        _responseHandler->sendManagementMessage(status);
    } else {
        std::cerr << "No response handler set." << std::endl;
    }
}
