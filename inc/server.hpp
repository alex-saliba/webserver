#ifndef SERVER_HPP
#define SERVER_HPP

#include <string>
#include <vector>
#include <map>
#include <set>
#include <stdexcept>
#include <limits>
#include "location.hpp"
#include "client.hpp"
#define DEFAULT_CLIENT_MAX_BODY_SIZE (1 * 1024 * 1024)

//class pour contenir la config d'un block server
class Server {
private:
    std::set<int> _listen_ports;
    std::vector<std::string> _server_names;
    size_t _client_max_body_size;
    std::map<int, std::string> _error_pages;
    std::vector<Location> _locations;

    // ADDED for Storing Fds for each server
    std::vector<int> _server_fds;

    // ADDED for storing Fds_ of each client
    std::map<int, Client> clients;



    static bool isValidPort(int port);
    static bool isValidErrorCode(int code);

public:
    Server();
    ~Server();

    //setters
    void addListenPort(int port);
    void addServerName(const std::string& name);
    void setClientMaxBodySize(size_t size_in_bytes);
    void addErrorPage(int code, const std::string& path);
    void addLocation(const Location& location);
    // added server_fd setter
    void addServerFd(int server_fd);
    //added client_fd & client data setter
    void addClient(int client_fd, const Client& client);

    //getters
    const std::set<int>& getListenPorts() const;
    const std::vector<std::string>& getServerNames() const;
    size_t getClientMaxBodySize() const;
    const std::map<int, std::string>& getErrorPages() const;
    std::string getErrorPage(int code) const;
    const std::vector<Location>& getLocations() const;

    // added server_fd getter
    const std::vector<int>& getServerFd() const;

    // added a getter for client struct
    std::map<int, Client>& getClientData();

    const Location* matchLocation(const std::string& request_path) const;

    // added to remove the client_fd from the map
    bool removeClientData(int client_fd);
};

#endif
