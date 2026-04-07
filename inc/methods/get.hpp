#ifndef GET_HPP
#define GET_HPP

#include "response.hpp"
#include "client.hpp"
#include "server.hpp"
#include "utils.hpp"
#include <string>
#include <vector>


Response handleGetRequest(const Client& client, const Server& server);

std::string getContentType(const std::string& filename);
std::string readFile(const std::string& path);

Response serveFile(const std::string& file_path);

std::string findIndexFile(const std::string& dir_path, const std::vector<std::string>& index_files);
Response serveDirectory(const std::string& dir_path, const std::string& request_path, bool autoindex);
Response generateDirectoryListing(const std::string& dir_path, const std::string& request_path);

#endif