// #ifndef WEBSERV_HPP
// # define WEBSERV_HPP

// // put these inside the class that actually uses them to keep it cleaner
// // 
// # include <iostream>
// # include "config.hpp"
// # include "server.hpp"
// # include "location.hpp"
// # include "serverconfig.hpp"
// # include "configparser.hpp"
// # include "utils.hpp"

// #include <sys/epoll.h>
// #include <netinet/in.h> // for struct sockaddr_in
// #include <vector>
// #include <string>
// #include <map>
// #include <fcntl.h>
// #include <string.h> // for memset() and strerror()
// #include <cstdlib> // for EXIT_FAILURE
// #include <unistd.h> // for close() to close fd
// #include <algorithm> // for std::find()

// #define MAX_EVENTS 1024

// class Webserv {
//     private:

//         // int server_fd;  // store server_fd
//         int epoll_fd;   // store epoll instance

//         // CHECK IF I HAVE TO PREALLOCATE A CERTAIN MAX SIZE FOR THE VECTOR FOR EPOLL_WAIT()
//         std::vector<epoll_event> events; // vector holding all the epoll events


//         // std::map<int, std::string> client_buffers;    // store client fds

//         /* FUNCTIONS */

//         void createServerSocket(std::vector<Server> &servers);  // create server_fd socket
//         void setupEpoll(std::vector<Server> &servers); // create epoll instance
//         void eventLoop(std::vector<Server> &servers); // event loop to manage the new events
//         bool isServerFd(int fd, std::vector<Server> &servers);
//         void cleanupClient(Server* server, int fd);
//         // bool isHttpRequestComplete(const std::string &read_buffer);


//     public:

//         Webserv();  // constructor
//         ~Webserv(); // destructor

//         void run(std::vector<Server> &servers); // public function that will start in main.cpp

// };


// #endif
#ifndef WEBSERV_HPP
# define WEBSERV_HPP

# include <iostream>
# include "config.hpp"
# include "server.hpp"
# include "location.hpp"
# include "serverconfig.hpp"
# include "configparser.hpp"
# include "utils.hpp"
# include "methods/cgi.hpp" // For CgiJob struct

#include <sys/epoll.h>
#include <netinet/in.h>
#include <vector>
#include <string>
#include <map>
#include <fcntl.h>
#include <string.h>
#include <cstdlib>
#include <unistd.h>
#include <algorithm>

#define MAX_EVENTS 1024

class Webserv {
    private:
        int epoll_fd;
        std::vector<epoll_event> events;
        // Map to track active CGI jobs, using the pipe's file descriptor as the key
        std::map<int, CgiJob> cgi_jobs;

        /* FUNCTIONS */
        void createServerSocket(std::vector<Server> &servers);
        void setupEpoll(std::vector<Server> &servers);
        void eventLoop(std::vector<Server> &servers);
        bool isServerFd(int fd, std::vector<Server> &servers);
        void cleanupClient(Server* server, int fd);

        // Corrected function declaration
        void handleCgiEvent(int fd); // <-- REMOVED 'servers' PARAMETER
        void checkCgiTimeouts();

    public:
        Webserv();
        ~Webserv();

        void run(std::vector<Server> &servers);
};


#endif