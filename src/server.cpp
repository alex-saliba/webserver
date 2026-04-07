#include "server.hpp"
#include "utils.hpp"
#include <algorithm>
#include <limits>
#include <iostream>
#include <cctype>
#include <sstream>
#include <cstdlib>
#include "utils.hpp"


// fonction pour check si on a un port valable
bool Server::isValidPort(int port) { return port > 0 && port <= std::numeric_limits<unsigned short>::max(); }
//fonction pour check si on a un code d'erreur valable
bool Server::isValidErrorCode(int code) { return code >= 400 && code <= 599; }

// Constructor et Destructor
Server::Server() :
    _listen_ports(),
    _server_names(),
    _client_max_body_size(DEFAULT_CLIENT_MAX_BODY_SIZE),
    _error_pages(),
    _locations()
{}
Server::~Server() {}

//fonction pour ajouter le port d'écoute avec validation
void Server::addListenPort(int port) {
    if (!isValidPort(port)) {
        std::stringstream ss_limit;
        ss_limit << std::numeric_limits<unsigned short>::max(); //max = 65535
        throw std::range_error("Invalid port number: " + intToStringParser(port) + ". Port must be between 1 and " + ss_limit.str() + ".");
    }
    std::pair<std::set<int>::iterator, bool> result = _listen_ports.insert(port);
    if (!result.second) std::cerr << "Warning: Listen port " << port << " specified more than once." << std::endl;
}
//fonction pour ajouter le nom du serveur en le transformant en majiscule
void Server::addServerName(const std::string& name) {
    if (name.empty()) throw std::invalid_argument("Server name cannot be empty.");
    std::string lower_name = name;
    std::transform(lower_name.begin(), lower_name.end(), lower_name.begin(), (int(*)(int))std::tolower); //on tappe tout en majiscule
    bool found = false;
    for (std::vector<std::string>::const_iterator it = _server_names.begin(); it != _server_names.end(); ++it) if (*it == lower_name) { found = true; break; } //verification de duplications
    if (found) std::cerr << "Warning: Server name '" << lower_name << "' specified more than once in the same server block." << std::endl;
    _server_names.push_back(lower_name);
}
//on fixe la taille du body size
void Server::setClientMaxBodySize(size_t size_in_bytes) { _client_max_body_size = size_in_bytes; }
//on ajoute les pages des codes d'erreur avec validation
void Server::addErrorPage(int code, const std::string& path) {
    if (!isValidErrorCode(code)) throw std::invalid_argument("Invalid HTTP status code (" + intToStringParser(code) + ") for error page. Must be between 400 and 599.");
    if (path.empty()) throw std::invalid_argument("Error page path cannot be empty for code " + intToStringParser(code) + ".");
    if (path[0] != '/') std::cerr << "Warning: Error page path '" << path << "' for code " << code << " does not start with '/'. Ensure this is the intended URI." << std::endl;
    std::pair<std::map<int, std::string>::iterator, bool> result = _error_pages.insert(std::make_pair(code, path));
    if (!result.second) {
         _error_pages[code] = path;
         std::cerr << "Warning: Overwriting existing error page for code " << code << " with path '" << path << "'." << std::endl;
    }
}

void Server::addLocation(const Location& location) {
    if (location.getPath().empty()) throw std::invalid_argument("Cannot add a location with an empty path.");
    _locations.push_back(location);
}

void Server::addServerFd(int server_fd) {
    // ANY CHECKS OF ARGUMENT VALUES NEEDED TO AVOID BUGS?
    _server_fds.push_back(server_fd);
}

void Server::addClient(int client_fd, const Client& client) {
    if (client_fd < 0) {
        std::cerr << "Error: Trying to add client with invalid fd: " << client_fd << std::endl;
        return;
    }

    // check if client_fd already exists
    std::map<int, Client>::iterator it = clients.find(client_fd);
    if (it != clients.end()) {
        std::cerr << "Warning: Client fd " << client_fd << " already exists." << std::endl;
        return;
    }
    clients.insert(std::pair<int, Client>(client_fd, client));
    // clients[client_fd] = client;
}

const std::vector<int>& Server::getServerFd() const {
    // ANY CHECKS OF ARGUMENT VALUES NEEDED TO AVOID BUGS?
    return (_server_fds);
}

std::map<int, Client>& Server::getClientData() {
    // ANY CHECKS OF ARGUMENT VALUES NEEDED TO AVOID BUGS?
    return (clients);
}

bool Server::removeClientData(int client_fd) {
    // ANY CHECKS OF ARGUMENT VALUES NEEDED TO AVOID BUGS?
    return (clients.erase(client_fd) > 0);
}



// les getters de la classe server
const std::set<int>& Server::getListenPorts() const { return _listen_ports; }
const std::vector<std::string>& Server::getServerNames() const { return _server_names; }
size_t Server::getClientMaxBodySize() const { return _client_max_body_size; }
const std::map<int, std::string>& Server::getErrorPages() const { return _error_pages; }
std::string Server::getErrorPage(int code) const {
    std::map<int, std::string>::const_iterator it = _error_pages.find(code);
    return (it != _error_pages.end()) ? it->second : "";
}
const std::vector<Location>& Server::getLocations() const { return _locations; }

//tu lui donne une url et ça te trouve la location la plus proche de ce path

const Location* Server::matchLocation(const std::string& request_path) const {
    const Location* best_match = NULL;
    size_t best_length = 0;
    
    if (_locations.empty()) return NULL;
    
    for (std::vector<Location>::const_iterator it = _locations.begin(); it != _locations.end(); ++it) {
        const std::string& loc_path = it->getPath();
        size_t current_length = loc_path.length();
        
        // Vérifier si request_path commence par loc_path
        bool is_prefix = (request_path.compare(0, current_length, loc_path) == 0);

        if (!is_prefix && loc_path.length() > 0 && loc_path[loc_path.length() - 1] == '/') {
            std::string loc_path_without_slash = loc_path.substr(0, loc_path.length() - 1);
            if (request_path == loc_path_without_slash) {
                is_prefix = true;
            }
        }
        
        if (is_prefix) {
            bool valid_match = false;
            
            if (request_path.length() == current_length) {
                // Correspondance exacte: /upload == /upload
                valid_match = true;
            } else if (request_path.length() > current_length) {
                // Vérifier le caractère suivant
                char next_char = request_path[current_length];
                if (next_char == '/' || loc_path[loc_path.length()-1] == '/') {
                    // /upload/ matche /upload/test.txt
                    // ou /upload matche /upload/test.txt
                    valid_match = true;
                }
            } else if (request_path.length() < current_length) {
                valid_match = true;
            }
            
            if (valid_match && current_length > best_length) {
                best_match = &(*it);
                best_length = current_length;
            }
        }
    }
    
    return best_match;
}