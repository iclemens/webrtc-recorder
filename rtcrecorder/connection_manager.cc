#include "connection_manager.hh"
#include <unistd.h>
#include <sys/stat.h>
#include <stdexcept>

/**
 * Convert errno to string.
 */
std::string strerror_cpp(int errnum)
{
    char buffer[512];
    strerror_r(errnum, buffer, 512);
    return std::string(buffer);
}
    
/**
 * Attempts to create the specified directory.
 */
int createDirectory(std::string dirname, mode_t mode=750, bool containsFilename=false)
{
    char _path[PATH_MAX];

    // Copy the directory name into a temporary variable.
    if(dirname.length() > sizeof(_path) - 1) {
        errno = ENAMETOOLONG;
        return -1;
    }

    strcpy(_path, dirname.c_str());
    char *p;

    // Loop over path
    for(p = _path + 1; *p; p++) {
        if(*p == '/') {
            *p = '\0';

            // Create the directory, ignore error if it already existed.
            if(mkdir(_path, mode) != 0) {
                if(errno != EEXIST) {
                    return -1;
                }
            }

            *p = '/';
        }
    }

    // Ignore last part of the name as it is a filename.
    if(containsFilename) {
        return 0;
    }

    // The last part is a directory, make sure it exists.
    if(mkdir(_path, mode) != 0) {
        if(errno != EEXIST) {
            return -1;
        }
    }

    return 0;
}

ConnectionManager::ConnectionManager(std::shared_ptr<AbstractConnectionEventHandler> eventHandler, 
                                     rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> peer_connection_factory,
                                     std::string dataDirectory,
                                     std::string logDirectory)
    : _eventHandler(eventHandler), _peer_connection_factory(peer_connection_factory), _logDirectory(logDirectory), _dataDirectory(dataDirectory)
{
}


ConnectionManager::~ConnectionManager()
{
}


void ConnectionManager::addStunServer(std::string uri)
{
    webrtc::PeerConnectionInterface::IceServer ice_server;
    ice_server.uri = uri;
    _config.servers.push_back(ice_server);   
}


void ConnectionManager::addTurnServer(std::string uri, std::string username, std::string password)
{
    webrtc::PeerConnectionInterface::IceServer turn_server;
    turn_server.uri = uri;
    turn_server.username = username;
    turn_server.password = password;
    _config.servers.push_back(turn_server);
}

std::string ConnectionManager::buildDataFilename(Datafile datafile)
{
    if(datafile.name.compare("") == 0 || datafile.format.compare("") == 0 || 
        datafile.bucket.compare("") == 0 || datafile.key.compare("") == 0)
        throw std::runtime_error("field required to build filename is missing from token");


    std::string path = _dataDirectory + "/" + datafile.bucket + "/" + datafile.key;

    if(createDirectory(path, 750, true) != 0) {
        std::cerr << "mkdir returned error: " << strerror_cpp(errno) << std::endl;
        throw std::runtime_error("Could not create output directory.");
    }

    return path;
}

std::string ConnectionManager::buildLogFilename(Datafile datafile)
{
    if(datafile.name.compare("") == 0 || datafile.format.compare("") == 0 ||
        datafile.bucket.compare("") == 0 || datafile.key.compare("") == 0)
        throw std::runtime_error("field required to build filename is missing from token");

    std::string path = _logDirectory + "/" + datafile.bucket + "/" + datafile.key + ".logrec";

    if(createDirectory(path, 750, true) != 0) {
        std::cerr << "mkdir returned error: " << strerror_cpp(errno) << std::endl;
        throw std::runtime_error("Could not create output directory.");
    }

    return path;
}

std::unique_ptr<Connection>& ConnectionManager::createConnection(std::string id, Datafile datafile, std::string clientId, std::string groupId)
{
    sweep();

    std::string datafilename = buildDataFilename(datafile);
    std::string logfilename = buildLogFilename(datafile);

    _connections[id] = std::unique_ptr<Connection>(new Connection(id, datafilename, logfilename, datafile, clientId, groupId, _config, _peer_connection_factory, _eventHandler));

    return (*this)[id];
}


std::unique_ptr<Connection>& ConnectionManager::operator[](std::string id)
{
    sweep();

    if(_connections.find(id) == _connections.end())
        throw std::runtime_error("invalid connection");

    return _connections[id];
}


int ConnectionManager::count()
{
    sweep();

    int counter = 0;

    for (auto it = _connections.begin(); it != _connections.end(); it++) {
        if(it->second->is_active())
            counter += 1;
    }

    return counter;
}


Json::Value ConnectionManager::get_status()
{
    Json::Value statusList = Json::Value(Json::arrayValue);

    for (auto it = _connections.begin(); it != _connections.end(); it++) {
        statusList.append(it->second->get_status());
    }

    return statusList;
}


void ConnectionManager::sweep()
{
    for (auto it = _connections.begin(); it != _connections.end();) {
        if (it->second->is_finished()) {
            std::cerr << "-------- Cleaning up connection ----------" << std::endl;
            _connections.erase(it++);
        } else {
            it++;
        }
    }
}


void ConnectionManager::destroyConnection(std::string id)
{
    _connections.erase(id);
}
