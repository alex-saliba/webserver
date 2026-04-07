
#include "utils_webserv.hpp"

// helper function to close all server_fds when we have an exception caught. 
void exitCloseAllServerFds(std::vector<Server> &servers) {
	// iterate over each server and then close all server_fd inside the set.
	for (std::vector<Server>::iterator servers_it = servers.begin(); servers_it != servers.end(); ++servers_it) { 
			const std::vector<int>& server_fds = servers_it->getServerFd(); // get server file descriptors of current server
			// iterate over set and close each fd
			for (std::vector<int>::const_iterator server_fds_it = server_fds.begin(); server_fds_it != server_fds.end(); ++server_fds_it) {
				// close fd
				close(*server_fds_it);
				std::cout << "Closed server_fd: " << *server_fds_it << std::endl;
			}
		}
}
