#include "util.hh"

#include <sys/statvfs.h>
#include <sys/types.h>
#include <sys/sysinfo.h>
#include <dirent.h>
#include <ifaddrs.h>

#include <netinet/in.h>
#include <netinet/ip.h>
#include <arpa/inet.h>

/**
 * Create a list of all files and/or directories in a given directory.
 */
std::vector<std::string> listDir(std::string directory, filter f) {
    std::vector<std::string> result;
    DIR *dp = opendir(directory.c_str());

    if (dp != NULL) {
        int count = 0;
        while(struct dirent *ep = readdir(dp)) {           
            if(ep->d_name[0] == '.')
                continue;

            if(ep->d_type == DT_REG && (f == files || f == everything))
                result.push_back(ep->d_name);

            if(ep->d_type == DT_DIR && (f == directories || f == everything))
                result.push_back(ep->d_name);
        }

        closedir(dp);

        return result;
    }
    
    return result;
}

/**
 * Recursively list all files in a directory.
 */
std::vector<std::string> listFilesRecursively(std::string directory) {
    std::vector<std::string> result;

    // Recurse into child directories
    std::vector<std::string> children = listDir(directory, filter::directories);

    for(const auto& child: children) {
        std::vector<std::string> childFiles = listFilesRecursively(directory + "/" + child);

        for(const auto& file: childFiles) {
            result.push_back(child + "/" + file);
        }
    }

    // Add any local files
    std::vector<std::string> files = listDir(directory, filter::files);

    for(const auto& file: files) {
        result.push_back(file);
    }

    return result;
}
