#ifndef UTILS_WEBSERV_HPP
#define UTILS_WEBSERV_HPP

#include <algorithm>
#include "server.hpp"
#include <unistd.h> // for close()
#include <iostream> // for cout and endl

void exitCloseAllServerFds(std::vector<Server>& servers);

#endif
