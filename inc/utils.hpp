#ifndef UTILS_HPP
#define UTILS_HPP

#include <string>
#include <webserv.hpp>
#include <sys/stat.h>

std::string urlDecode(const std::string& str);
std::string toLower(const std::string& input);
std::string trim(const std::string &s);
std::string intToStringSrv(int value);
std::string intToString(int value);
std::string intToStringParser(int value);
void printServerDetails(const Server& server);
void printLocationDetails(const Location& location);
void displayFullConfig(const ServerConfig& config);


bool fileExists(const std::string& path);
#endif