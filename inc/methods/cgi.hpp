// #ifndef CGI_HPP
// #define CGI_HPP

// #include "server.hpp"
// #include "client.hpp"
// #include "response.hpp"
// #include <string>            // std::string
// #include <iostream>          // std::cout, std::cerr
// #include <sstream>           // std::ostringstream, std::istringstream
// #include <cstdlib>           // setenv(), getenv()
// #include <cstring>           // strerror()
// #include <unistd.h>          // fork(), pipe(), execve(), dup2(), close(), access(), chdir()
// #include <sys/wait.h>        // waitpid(), WIFEXITED(), WEXITSTATUS()
// #include <sys/stat.h>        // stat(), S_IXUSR, S_IXGRP, S_IXOTH
// #include <errno.h>           // errno
// #include <signal.h>          // signal handling

// struct CgiJob {
//     pid_t pid;
//     int pipe_fd;
//     std::string output;
//     std::string script_path;
//     std::string interpreter;
//     int client_fd;
// };


// bool isCgiRequest(const Client& client, const Server& server);
// Response handleCgiRequest(const Client& client, const Server& server);
// std::string extractScriptName(const std::string& request_path);
// std::string extractQueryString(const std::string& request_path);
// std::string extractPortFromHost(const std::string& host);
// std::string getFileExtension(const std::string& filename);
// bool isExecutable(const std::string& path);
// void setupCgiEnvironment(const Client& client);
// void executeCgiScript(const std::string& interpreter, const std::string& script_name, const std::string& extension);
// std::string readCgiOutput(int fd);
// Response parseCgiOutput(const std::string& cgi_output);
// void parseCgiHeaders(const std::string& headers, Response& response);
// Response createCgiErrorResponse(int exit_code, const std::string& cgi_output);
// void printAllCgiEnvironment();

// #endif

#ifndef CGI_HPP
#define CGI_HPP

#include "server.hpp"
#include "client.hpp"
#include "response.hpp"
#include <string>
#include <iostream>
#include <sstream>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <errno.h>
#include <signal.h>
#include <ctime> // For time_t

// Timeout for CGI scripts in seconds
#define CGI_TIMEOUT 5

// This struct now holds all necessary info for an asynchronous CGI job
struct CgiJob {
    pid_t       pid;
    int         pipe_fd;        // The read-end of the pipe from the CGI script's stdout
    int         client_fd;      // The fd of the client that made the request
    std::string output;         // To buffer the output from the script
    time_t      start_time;     // To track the script's execution time for timeouts
    Client* client_instance; // Pointer to the client instance
    const Server* server_instance; // Pointer to the server instance

    // Default constructor
    CgiJob() : pid(-1), pipe_fd(-1), client_fd(-1), start_time(0), client_instance(NULL), server_instance(NULL) {}
};


// Function prototypes
bool isCgiRequest(const Client& client, const Server& server);
void startCgiRequest(Client& client, const Server& server, int epoll_fd, std::map<int, CgiJob>& cgi_jobs);
std::string extractScriptName(const std::string& request_path);
std::string extractQueryString(const std::string& request_path);
std::string extractPortFromHost(const std::string& host);
std::string getFileExtension(const std::string& filename);
bool isExecutable(const std::string& path);
void setupCgiEnvironment(const Client& client, const Location* location);
void executeCgiScript(const std::string& interpreter, const std::string& script_name);
Response parseCgiOutput(const std::string& cgi_output);
void parseCgiHeaders(const std::string& headers, Response& response);
Response createCgiErrorResponse(int exit_code, const std::string& cgi_output);

#endif