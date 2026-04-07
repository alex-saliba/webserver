#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include <vector>
#include <string>
#include <stdexcept>
#include "server.hpp"


//classe pour contenir tous les blocs servers du program
class ServerConfig {
private:
    std::vector<Server> _servers;
    static std::string normalizeHost(const std::string& host);
    ServerConfig(const ServerConfig&);
    ServerConfig& operator=(const ServerConfig&);

public:
    ServerConfig();
    ~ServerConfig();

    void addServer(const Server& server);
    const std::vector<Server>& getServers() const;

    const Server* findServer(const std::string& host, int port) const;
};

#endif