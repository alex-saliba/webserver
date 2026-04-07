#ifndef DELETE_HPP
#define DELETE_HPP

#include "response.hpp"
#include "client.hpp"
#include "server.hpp"
#include <string>


Response handleDeleteRequest(const Client& client, const Server& server);
bool isPathSafe(const std::string& full_path, const std::string& root);
bool deleteFile(const std::string& path);

#endif