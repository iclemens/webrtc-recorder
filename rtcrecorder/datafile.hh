#ifndef __DATAFILE_H__
#define __DATAFILE_H__

struct Datafile
{
    std::string bucket;
    std::string key;

    std::string name;
    std::string format;

    std::string sessionId;
    std::string datafileId;
};

#endif
