// #include "methods/cgi.hpp"
// #include "response.hpp"
// #include "utils.hpp"
// #include <iostream>         // std::cout, std::cerr
// #include <sstream>          // std::ostringstream, std::istringstream
// #include <cstdlib>          // setenv(), getenv()
// #include <cstring>          // strerror()
// #include <unistd.h>         // fork(), pipe(), execve(), dup2(), close(), access(), chdir()
// #include <sys/wait.h>       // waitpid(), WIFEXITED(), WEXITSTATUS()
// #include <sys/stat.h>       // stat(), S_IXUSR, S_IXGRP, S_IXOTH
// #include <errno.h>          // errno
// #include <signal.h>         // signal handling
// #include <fcntl.h> // fcntl()
// // ============================================================================
// // MAIN CGI INTERFACE
// // ============================================================================
// static pid_t cgi_pid = -1;

// void cgiTimeoutHandler(int sig) {

//     (void)sig;
//     if (cgi_pid > 0) {
//         kill(cgi_pid, SIGKILL);
//         std::cerr << "[TIMEOUT] CGI script exceeded time limit and was killed (pid " << cgi_pid << ")" << std::endl;
//     }
// }

// /**
//  * Check if the current request should be handled as a CGI request
//  * Validates location, method, file extension, interpreter availability
//  */
// bool isCgiRequest(const Client& client, const Server& server) {
//     std::string request_path = client.getRequestPath();

//     const Location* location = server.matchLocation(request_path);
//     if (!location)
//         return false;

//     if (!location->isMethodAllowed(client.getMethod()))
//         return false;
    
//     std::string script_name = extractScriptName(request_path);
//     std::string file_extension = getFileExtension(script_name);
//     if (file_extension.empty()) {
//         return false;
//     }

//     if (!location->hasCgiFor(file_extension)) {
//         return false;
//     }

//     std::string full_path = location->getRoot() + script_name;
//     if (!fileExists(full_path)) {
//         return false;
//     }
    
//     std::string interpreter = location->getCgiInterpreter(file_extension);
//     if (!fileExists(interpreter) || !isExecutable(interpreter)) {
//         return false;
//     }
    
//     return true;
// }

// /**
//  * Execute CGI script and return HTTP response
//  * Handles fork/exec, pipe communication, environment setup, and output parsing
//  */
// // Response handleCgiRequest(const Client& client, const Server& server) {
// //     std::cout << "[CGI] Processing CGI request: " << client.getRequestPath() << std::endl;
    
// //     // Extract script information
// //     std::string script_name = extractScriptName(client.getRequestPath());
// //     std::string extension = getFileExtension(script_name);
    
// //     const Location* location = server.matchLocation(client.getRequestPath());
// //     if (!location) {
// //         return Response::createErrorResponse(500, "Internal Server Error - No location");
// //     }
    
// //     std::string interpreter = location->getCgiInterpreter(extension);
// //     std::string root = location->getRoot();
// //     std::string script_path;
    
// //     if (script_name[0] == '/') {
// //         script_path = root + script_name;
// //     } else {
// //         script_path = root + "/" + script_name;
// //     }


// //     // std::cout << "[DEBUG] Root: " << root << std::endl;
// //     // std::cout << "[DEBUG] Script name: " << script_name << std::endl;
// //     // std::cout << "[DEBUG] Script path: " << script_path << std::endl;
// //     // std::cout << "[DEBUG] Interpreter: " << interpreter << std::endl;
// //     // std::cout << "[DEBUG] Extension: " << extension << std::endl;
    
// //     if (!fileExists(script_path)) {
// //         std::cerr << "[ERROR] Script file not found: " << script_path << std::endl;
// //         return Response::createErrorResponse(404, "CGI Script not found");
// //     }

// //     // Create pipes for parent-child communication
// //     int pipe_in[2];   // Parent → Child (stdin)
// //     int pipe_out[2];  // Child → Parent (stdout)
    
// //     if (pipe(pipe_in) == -1 || pipe(pipe_out) == -1) {
// //         std::cerr << "[ERROR] Failed to create pipes: " << strerror(errno) << std::endl;
// //         return Response::createErrorResponse(500, "Pipe creation failed");
// //     }
    
// //     // Set up CGI environment variables
// //     setupCgiEnvironment(client);
    
// //     // Debug filesystem checks (commented out for production)
// //     /*
// //     char* cwd = getcwd(NULL, 0);
// //     if (cwd) {
// //         std::cout << "[DEBUG] Parent working directory: " << cwd << std::endl;
// //         free(cwd);
// //     }
    
// //     std::cout << "[DEBUG] Script path: " << script_path << std::endl;
// //     std::cout << "[DEBUG] Script exists? " << (fileExists(script_path) ? "YES" : "NO") << std::endl;
    
// //     if (fileExists(script_path)) {
// //         std::cout << "[DEBUG] Script is readable? " << (access(script_path.c_str(), R_OK) == 0 ? "YES" : "NO") << std::endl;
// //     }
    
// //     std::string test_relative = script_name;
// //     if (test_relative[0] == '/') {
// //         test_relative = test_relative.substr(1);
// //     }
// //     std::cout << "[DEBUG] Relative path: " << test_relative << std::endl;
// //     std::cout << "[DEBUG] Relative exists? " << (access(test_relative.c_str(), R_OK) == 0 ? "YES" : "NO") << std::endl;
    
// //     std::cout << "[DEBUG] Directory listing:" << std::endl;
// //     system("ls -la .");
// //     system("ls -la www/");
// //     system("ls -la www/cgi-bin/ || echo 'cgi-bin not found'");
// //     */

// //     // Fork process to execute CGI script
// //     pid_t pid = fork();
    
// //     if (pid == -1) {
// //         close(pipe_in[0]); close(pipe_in[1]);
// //         close(pipe_out[0]); close(pipe_out[1]);
// //         return Response::createErrorResponse(500, "Fork failed");
// //     }
    
// //     if (pid == 0) {
// //         // Child process: execute CGI script
// //         // std::cout << "[DEBUG] [CGI] Child process starting CGI execution" << std::endl;
        
// //         // Redirect stdin/stdout to pipes
// //         dup2(pipe_in[0], STDIN_FILENO);
// //         dup2(pipe_out[1], STDOUT_FILENO);
// //         dup2(pipe_out[1], STDERR_FILENO);
        
// //         // Close unused pipe descriptors
// //         close(pipe_in[0]); close(pipe_in[1]);
// //         close(pipe_out[0]); close(pipe_out[1]);
        
// //         // Change to correct working directory
// //         std::string work_dir = location->getRoot();
// //         if (chdir(work_dir.c_str()) != 0) {
// //             std::cerr << "[ERROR] Child: Cannot chdir to " << work_dir << std::endl;
// //             exit(1);
// //         }
        
// //         // Execute the CGI script
// //         executeCgiScript(interpreter, script_name, extension);
        
// //         std::cerr << "[ERROR] Child: Failed to execute CGI script" << std::endl;
// //         exit(1);
        
// //     } else {
// //         // Parent process: handle communication with child
// //         // std::cout << "[DEBUG] [CGI] Parent waiting for child process " << pid << std::endl;
        
// //         // Close unused pipe ends
// //         close(pipe_in[0]);
// //         close(pipe_out[1]);
        
// //         // Send POST data if present
// //         if (client.getMethod() == "POST" && !client.getBody().empty()) {
// //             // std::cout << "[DEBUG] [CGI] Sending " << client.getBody().length() << " bytes of POST data" << std::endl;
// //             ssize_t written = write(pipe_in[1], client.getBody().c_str(), client.getBody().length());
// //             if (written == -1) {
// //                 std::cerr << "[ERROR] Failed to send POST data" << std::endl;
// //             }
// //         }
// //         close(pipe_in[1]);  // Signal EOF to child
        
// //         // Read CGI output
// //         std::string cgi_output = readCgiOutput(pipe_out[0]);
// //         close(pipe_out[0]);
        
// //         // Wait for child process to complete
// //         int status;
// //         if (waitpid(pid, &status, 0) == -1) {
// //             return Response::createErrorResponse(500, "Process wait failed");
// //         }
                
// //         // Check exit status and return appropriate response
// //         if (WIFEXITED(status)) {
// //             int exit_code = WEXITSTATUS(status);
// //             std::cout << "[CGI] Script exited with code: " << exit_code << std::endl;
            
// //             if (exit_code == 0) {
// //                 return parseCgiOutput(cgi_output);
// //             } else {
// //                 std::cerr << "[ERROR] CGI failed with exit code: " << exit_code << std::endl;
// //                 return createCgiErrorResponse(exit_code, cgi_output);
// //             }
// //         } else {
// //             return Response::createErrorResponse(500, "CGI process terminated abnormally");
// //         }
// //     }
// // }
// Response handleCgiRequest(const Client& client, const Server& server) {
//     std::cout << "[CGI] Processing CGI request: " << client.getRequestPath() << std::endl;

//     std::string script_name = extractScriptName(client.getRequestPath());
//     std::string extension = getFileExtension(script_name);
//     const Location* location = server.matchLocation(client.getRequestPath());

//     if (!location) {
//         return Response::createErrorResponse(500, "Internal Server Error - No location");
//     }

//     std::string interpreter = location->getCgiInterpreter(extension);
//     std::string root = location->getRoot();
//     std::string script_path = (script_name[0] == '/') ? (root + script_name) : (root + "/" + script_name);

//     if (!fileExists(script_path)) {
//         std::cerr << "[ERROR] Script file not found: " << script_path << std::endl;
//         return Response::createErrorResponse(404, "CGI Script not found");
//     }

//     int pipe_in[2];   // Parent → Child (stdin)
//     int pipe_out[2];  // Child → Parent (stdout)

//     if (pipe(pipe_in) == -1 || pipe(pipe_out) == -1) {
//         std::cerr << "[ERROR] Failed to create pipes: " << strerror(errno) << std::endl;
//         return Response::createErrorResponse(500, "Pipe creation failed");
//     }

//     setupCgiEnvironment(client);
//     pid_t pid = fork();
//     cgi_pid = pid;

//     if (pid == -1) {
//         close(pipe_in[0]); close(pipe_in[1]);
//         close(pipe_out[0]); close(pipe_out[1]);
//         return Response::createErrorResponse(500, "Fork failed");
//     }

//     if (pid == 0) {
//         dup2(pipe_in[0], STDIN_FILENO);
//         dup2(pipe_out[1], STDOUT_FILENO);
//         dup2(pipe_out[1], STDERR_FILENO);

//         close(pipe_in[0]); close(pipe_in[1]);
//         close(pipe_out[0]); close(pipe_out[1]);

//         std::string work_dir = location->getRoot();
//         if (chdir(work_dir.c_str()) != 0) {
//             std::cerr << "[ERROR] Child: Cannot chdir to " << work_dir << std::endl;
//             exit(1);
//         }

//         executeCgiScript(interpreter, script_name, extension);
//         std::cerr << "[ERROR] Child: Failed to execute CGI script" << std::endl;
//         exit(1);
//     } else {
//         close(pipe_in[0]);
//         close(pipe_out[1]);

//         if (client.getMethod() == "POST" && !client.getBody().empty()) {
//             write(pipe_in[1], client.getBody().c_str(), client.getBody().length());
//         }
//         close(pipe_in[1]);

//         // Add timeout alarm
//         signal(SIGALRM, cgiTimeoutHandler);
//         alarm(5);  // Set timeout to 5 seconds

//         std::string cgi_output = readCgiOutput(pipe_out[0]);
//         close(pipe_out[0]);

//         int status;
//         if (waitpid(pid, &status, 0) == -1) {
//             alarm(0); // Cancel alarm
//             cgi_pid = -1;
//             return Response::createErrorResponse(500, "Process wait failed");
//         }

//         alarm(0);  // Cancel alarm if child finished
//         cgi_pid = -1;

//         if (WIFEXITED(status)) {
//             int exit_code = WEXITSTATUS(status);
//             std::cout << "[CGI] Script exited with code: " << exit_code << std::endl;

//             if (exit_code == 0) {
//                 return parseCgiOutput(cgi_output);
//             } else {
//                 std::cerr << "[ERROR] CGI failed with exit code: " << exit_code << std::endl;
//                 return createCgiErrorResponse(exit_code, cgi_output);
//             }
//         } else {
//             return Response::createErrorResponse(500, "CGI process terminated abnormally");
//         }
//     }
// }


// // ============================================================================
// // UTILITY FUNCTIONS
// // ============================================================================

// /**
//  * Extract script name from request path (remove query string)
//  * Converts "/script.php?param=value" to "/script.php"
//  */
// std::string extractScriptName(const std::string& request_path) {
//     size_t question_pos = request_path.find('?');
//     if (question_pos != std::string::npos) {
//         return request_path.substr(0, question_pos);
//     }
//     return request_path;
// }

// /**
//  * Get file extension including the dot
//  * Returns ".php", ".py", etc. or empty string if no extension
//  */
// std::string getFileExtension(const std::string& filename) {
//     size_t dot_pos = filename.find_last_of('.');
//     if (dot_pos == std::string::npos || dot_pos == filename.length() - 1) {
//         return "";
//     }
//     return filename.substr(dot_pos);
// }

// /**
//  * Extract query string from URL
//  * Converts "/script.php?name=value&id=123" to "name=value&id=123"
//  */
// std::string extractQueryString(const std::string& request_path) {
//     size_t question_pos = request_path.find('?');
//     if (question_pos != std::string::npos && question_pos < request_path.length() - 1) {
//         return request_path.substr(question_pos + 1);
//     }
//     return "";
// }

// /**
//  * Extract port from Host header
//  * Converts "localhost:8080" to "8080", defaults to "80"
//  */
// std::string extractPortFromHost(const std::string& host) {
//     size_t colon_pos = host.find(':');
//     if (colon_pos != std::string::npos && colon_pos < host.length() - 1) {
//         return host.substr(colon_pos + 1);
//     }
//     return "80";
// }

// /**
//  * Check if file has execute permissions
//  * Verifies user, group, or other execute permissions on file
//  */
// bool isExecutable(const std::string& path) {
//     struct stat file_stat;
//     if (stat(path.c_str(), &file_stat) != 0) {
//         return false;
//     }
    
//     return (file_stat.st_mode & S_IXUSR) || 
//            (file_stat.st_mode & S_IXGRP) || 
//            (file_stat.st_mode & S_IXOTH);
// }

// // ============================================================================
// // CGI ENVIRONMENT & EXECUTION
// // ============================================================================

// /**
//  * Set up CGI environment variables according to CGI/1.1 specification
//  * Configures REQUEST_METHOD, SCRIPT_NAME, QUERY_STRING, server info, etc.
//  */
// void setupCgiEnvironment(const Client& client) {
//     // Required CGI variables
//     setenv("REQUEST_METHOD", client.getMethod().c_str(), 1);
//     setenv("SERVER_PROTOCOL", client.getHttpVersion().c_str(), 1);
//     setenv("GATEWAY_INTERFACE", "CGI/1.1", 1);
//     setenv("REDIRECT_STATUS", "200", 1);  // Required for PHP CGI
    
//     // Script information
//     std::string script_name = extractScriptName(client.getRequestPath());
//     setenv("SCRIPT_NAME", script_name.c_str(), 1);
    
//     // Convert to relative path after chdir
//     std::string relative_script_filename = script_name;
//     if (relative_script_filename[0] == '/') {
//         relative_script_filename = relative_script_filename.substr(1);
//     }
    
//     setenv("SCRIPT_FILENAME", relative_script_filename.c_str(), 1);
//     setenv("REQUEST_URI", client.getRequestPath().c_str(), 1);
    
//     // Debug output (can be commented out)
//     // std::cout << "[DEBUG] SCRIPT_NAME: " << script_name << std::endl;
//     // std::cout << "[DEBUG] SCRIPT_FILENAME: " << relative_script_filename << std::endl;
    
//     // Query string processing
//     std::string query_string = extractQueryString(client.getRequestPath());
//     setenv("QUERY_STRING", query_string.c_str(), 1);
    
//     // Request body information
//     if (client.getMethod() == "POST") {
//         std::string content_length = intToStringSrv(client.getBody().length());
//         setenv("CONTENT_LENGTH", content_length.c_str(), 1);
//         setenv("CONTENT_TYPE", client.getContentType().c_str(), 1);
//     } else {
//         setenv("CONTENT_LENGTH", "0", 1);
//         setenv("CONTENT_TYPE", "", 1);
//     }
    
//     // Server information
//     std::string server_name = client.getHost();
//     size_t colon_pos = server_name.find(':');
//     if (colon_pos != std::string::npos) {
//         server_name = server_name.substr(0, colon_pos);
//     }
//     setenv("SERVER_NAME", server_name.c_str(), 1);
//     setenv("SERVER_PORT", extractPortFromHost(client.getHost()).c_str(), 1);
//     setenv("SERVER_SOFTWARE", "webserv/1.0", 1);
    
//     // Client information
//     setenv("REMOTE_ADDR", "127.0.0.1", 1);
//     setenv("REMOTE_HOST", "localhost", 1);
//     setenv("PATH_INFO", "", 1);
//     setenv("PATH_TRANSLATED", "", 1);
    
//     std::cout << "[CGI] Environment configured for " << client.getMethod() 
//               << " request to " << script_name << std::endl;
// }

// /**
//  * Execute CGI script with appropriate interpreter
//  * Handles PHP (interpreter only) vs Python/others (interpreter + script args)
//  */
// void executeCgiScript(const std::string& interpreter, const std::string& script_name, const std::string& extension) {

//     // Verify interpreter is executable
//     if (access(interpreter.c_str(), X_OK) != 0) {
//         exit(2);
//     }
    
//     // Calculate relative script path
//     std::string relative_script = script_name;
//     if (relative_script[0] == '/') {
//         relative_script = relative_script.substr(1);
//     }
    
//     // Verify script is readable
//     if (access(relative_script.c_str(), R_OK) != 0) {
//         exit(2);
//     }
    
//     // Execute based on script type
//     if (extension == ".php") {
//         char* args[2];
//         args[0] = const_cast<char*>(interpreter.c_str());
//         args[1] = NULL;
        
//         execve(args[0], args, environ);
        
//     } else {
//         char* args[3];
//         args[0] = const_cast<char*>(interpreter.c_str());
//         args[1] = const_cast<char*>(relative_script.c_str());
//         args[2] = NULL;
        
//         execve(args[0], args, environ);
//     }
    
//     // If execve fails
//     exit(1);
// }

// /**
//  * Read all output from CGI script
//  * Continuously reads from pipe until EOF, accumulating script output
//  */
// std::string readCgiOutput(int fd) {
//     std::string output;
//     char buffer[4096];
//     ssize_t bytes_read;
    
//     // std::cout << "[DEBUG] Reading CGI output..." << std::endl;
    
//     while ((bytes_read = read(fd, buffer, sizeof(buffer))) > 0) {
//         output.append(buffer, bytes_read);
//         // std::cout << "[DEBUG] Read " << bytes_read << " bytes from CGI" << std::endl;
//     }
    
//     // std::cout << "[CGI] Read " << output.length() << " bytes total from script" << std::endl;
//     return output;
// }

// // ============================================================================
// // OUTPUT PARSING
// // ============================================================================

// /**
//  * Parse CGI output into HTTP response
//  * Separates CGI headers from body content and builds proper HTTP response
//  */
// Response parseCgiOutput(const std::string& cgi_output) {
//     // std::cout << "[DEBUG] [CGI] Parsing " << cgi_output.length() << " bytes of output" << std::endl;
    
//     // Debug output (commented out for production)
//     /*
//     std::cout << "--- CGI OUTPUT START ---" << std::endl;
//     std::cout << cgi_output << std::endl;
//     std::cout << "--- CGI OUTPUT END ---" << std::endl;
//     */
    
//     // Look for header/body separator
//     size_t separator = cgi_output.find("\r\n\r\n");
//     if (separator == std::string::npos) {
//         separator = cgi_output.find("\n\n");
//         if (separator != std::string::npos) {
//             separator += 2;
//         }
//     } else {
//         separator += 4;
//     }
    
//     Response response(200);
    
//     if (separator != std::string::npos && separator < cgi_output.length()) {
//         // Parse headers and body separately
//         std::string cgi_headers = cgi_output.substr(0, separator - 2);
//         std::string cgi_body = cgi_output.substr(separator);
        
//         // std::cout << "[DEBUG] CGI Headers: '" << cgi_headers << "'" << std::endl;
//         // std::cout << "[DEBUG] CGI Body size: " << cgi_body.length() << " bytes" << std::endl;
        
//         parseCgiHeaders(cgi_headers, response);
//         response.setBody(cgi_body);
//     } else {
//         // No headers found, treat all as body
//         // std::cout << "[DEBUG] [CGI] No headers found, treating all output as body" << std::endl;
//         response.setBody(cgi_output, "text/html");
//     }
    
//     response.addDefaultHeaders();
//     return response;
// }

// /**
//  * Parse CGI headers and add them to HTTP response
//  * Processes Content-Type, Set-Cookie, and other CGI-generated headers
//  */
// void parseCgiHeaders(const std::string& headers, Response& response) {
//     std::istringstream stream(headers);
//     std::string line;
    
//     while (std::getline(stream, line)) {
//         // Remove trailing \r if present
//         if (!line.empty() && line[line.length()-1] == '\r') {
//             line.erase(line.length()-1);
//         }
        
//         if (line.empty()) continue;
        
//         // Find header separator
//         size_t colon_pos = line.find(':');
//         if (colon_pos == std::string::npos) continue;
        
//         std::string key = line.substr(0, colon_pos);
//         std::string value = line.substr(colon_pos + 1);
        
//         // Trim whitespace
//         key = trim(key);
//         value = trim(value);
        
//         // std::cout << "[DEBUG] CGI Header: '" << key << "' = '" << value << "'" << std::endl;
        
//         response.addHeader(key, value);
//     }
// }

// // ============================================================================
// // ERROR HANDLING
// // ============================================================================

// /**
//  * Create error response for failed CGI execution
//  * Generates HTML error page showing exit code and CGI output for debugging
//  */
// Response createCgiErrorResponse(int exit_code, const std::string& cgi_output) {
//     Response error_response(500);
//     error_response.addDefaultHeaders();
    
//     std::ostringstream html;
//     html << "<!DOCTYPE html><html><head><title>CGI Error</title></head><body>";
//     html << "<h1>CGI Error (Exit Code " << exit_code << ")</h1>";
//     html << "<h2>CGI Output:</h2>";
//     html << "<pre style='background:#f0f0f0;padding:10px;border:1px solid #ccc;overflow:auto;'>";
//     html << cgi_output;
//     html << "</pre>";
//     html << "<p><em>Fix the script and try again</em></p>";
//     html << "</body></html>";
    
//     error_response.setBody(html.str(), "text/html");
//     return error_response;
// }

// // ============================================================================
// // DEBUG UTILITIES
// // ============================================================================

// /**
//  * Debug function to print all CGI environment variables
//  * Displays all standard CGI variables for troubleshooting script execution
//  */
// void printAllCgiEnvironment() {
//     std::cout << "\n=== CGI ENVIRONMENT VARIABLES ===" << std::endl;
    
//     const char* vars[] = {
//         "REQUEST_METHOD", "SERVER_PROTOCOL", "GATEWAY_INTERFACE",
//         "SCRIPT_NAME", "SCRIPT_FILENAME", "REQUEST_URI", "QUERY_STRING",
//         "CONTENT_LENGTH", "CONTENT_TYPE", "SERVER_NAME", "SERVER_PORT",
//         "SERVER_SOFTWARE", "REMOTE_ADDR", "REMOTE_HOST", 
//         "PATH_INFO", "PATH_TRANSLATED", NULL
//     };
    
//     for (int i = 0; vars[i] != NULL; i++) {
//         const char* value = getenv(vars[i]);
//         std::cout << vars[i] << " = '" << (value ? value : "(not set)") << "'" << std::endl;
//     }
    
//     std::cout << "=================================" << std::endl;
// }


#include "methods/cgi.hpp"
#include "response.hpp"
#include "utils.hpp"
#include <fcntl.h>

// ============================================================================
// MAIN CGI INTERFACE
// ============================================================================

/**
 * Check if the current request should be handled as a CGI request.
 * Validates location, method, file extension, and interpreter availability.
 */
bool isCgiRequest(const Client& client, const Server& server) {
    std::string request_path = client.getRequestPath();
    const Location* location = server.matchLocation(request_path);

    if (!location) return false;

    // Check if the method is allowed by the location
    if (!location->isMethodAllowed(client.getMethod())) return false;

    std::string script_name = extractScriptName(request_path);
    std::string file_extension = getFileExtension(script_name);
    if (file_extension.empty() || !location->hasCgiFor(file_extension)) {
        return false;
    }

    std::string full_path = location->getRoot() + script_name;
    if (!fileExists(full_path)) {
        return false;
    }

    std::string interpreter = location->getCgiInterpreter(file_extension);
    return fileExists(interpreter) && isExecutable(interpreter);
}

/**
 * Starts a CGI script execution without blocking.
 * It forks a new process, sets up pipes for communication, and adds the
 * pipe's read end to the epoll instance for asynchronous I/O.
 */
void startCgiRequest(Client& client, const Server& server, int epoll_fd, std::map<int, CgiJob>& cgi_jobs) {
    std::cout << "[CGI] Starting non-blocking CGI request for client " << client.getClientFd() << std::endl;

    std::string request_path = client.getRequestPath();
    const Location* location = server.matchLocation(request_path);

    std::string script_name = extractScriptName(request_path);
    std::string extension = getFileExtension(script_name);
    std::string interpreter = location->getCgiInterpreter(extension);

    int pipe_in[2];  // Parent -> Child (for POST body)
    int pipe_out[2]; // Child -> Parent (for CGI output)

    if (pipe(pipe_in) == -1 || pipe(pipe_out) == -1) {
        std::cerr << "[ERROR] Pipe creation failed: " << strerror(errno) << std::endl;
        Response err = Response::createErrorResponse(500, "CGI pipe creation failed");
        client.setResponseToSend(err.toString());
        return;
    }

    pid_t pid = fork();
    if (pid == -1) {
        std::cerr << "[ERROR] Fork failed: " << strerror(errno) << std::endl;
        close(pipe_in[0]); close(pipe_in[1]);
        close(pipe_out[0]); close(pipe_out[1]);
        Response err = Response::createErrorResponse(500, "CGI fork failed");
        client.setResponseToSend(err.toString());
        return;
    }

    if (pid == 0) { // === CHILD PROCESS ===
        close(pipe_in[1]); // Close write end of parent-to-child pipe
        close(pipe_out[0]);// Close read end of child-to-parent pipe

        // Redirect child's stdin and stdout
        dup2(pipe_in[0], STDIN_FILENO);
        dup2(pipe_out[1], STDOUT_FILENO);
        dup2(pipe_out[1], STDERR_FILENO); // Redirect stderr to stdout to capture errors

        close(pipe_in[0]);
        close(pipe_out[1]);

        setupCgiEnvironment(client, location);
        
        std::string work_dir = location->getRoot();
        if (chdir(work_dir.c_str()) != 0) {
            std::cerr << "[ERROR] Child: Cannot chdir to " << work_dir << std::endl;
            exit(EXIT_FAILURE);
        }

        executeCgiScript(interpreter, script_name);
        // This part should not be reached if execve is successful
        std::cerr << "[ERROR] Child: Failed to execute CGI script" << std::endl;
        exit(EXIT_FAILURE);
    } else { // === PARENT PROCESS ===
        close(pipe_in[0]);  // Close read end of parent-to-child pipe
        close(pipe_out[1]); // Close write end of child-to-parent pipe

        // Send POST body to the CGI script if it exists
        if (client.getMethod() == "POST" && !client.getBody().empty()) {
            write(pipe_in[1], client.getBody().c_str(), client.getBody().length());
        }
        close(pipe_in[1]); // Close the pipe to signal EOF to the child

        // Make the read-end of the output pipe non-blocking
        if (fcntl(pipe_out[0], F_SETFL, O_NONBLOCK) < 0) {
            std::cerr << "[ERROR] Fcntl on pipe failed: " << strerror(errno) << std::endl;
            kill(pid, SIGKILL);
            close(pipe_out[0]);
            return;
        }

        // Add the pipe's read-end to epoll
        struct epoll_event event;
        event.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
        event.data.fd = pipe_out[0];
        if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, pipe_out[0], &event) < 0) {
            std::cerr << "[ERROR] Epoll_ctl for CGI pipe failed: " << strerror(errno) << std::endl;
            kill(pid, SIGKILL);
            close(pipe_out[0]);
            return;
        }

        // Create and store the CGI job
        CgiJob job;
        job.pid = pid;
        job.pipe_fd = pipe_out[0];
        job.client_fd = client.getClientFd();
        job.start_time = time(NULL);
        job.client_instance = &client;
        job.server_instance = &server;
        cgi_jobs[pipe_out[0]] = job;

        std::cout << "[CGI] Process " << pid << " started, listening on pipe fd " << pipe_out[0] << std::endl;
    }
}


// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

std::string extractScriptName(const std::string& request_path) {
    size_t question_pos = request_path.find('?');
    return (question_pos != std::string::npos) ? request_path.substr(0, question_pos) : request_path;
}

std::string getFileExtension(const std::string& filename) {
    size_t dot_pos = filename.find_last_of('.');
    return (dot_pos == std::string::npos || dot_pos == filename.length() - 1) ? "" : filename.substr(dot_pos);
}

std::string extractQueryString(const std::string& request_path) {
    size_t question_pos = request_path.find('?');
    return (question_pos != std::string::npos && question_pos < request_path.length() - 1) ? request_path.substr(question_pos + 1) : "";
}

std::string extractPortFromHost(const std::string& host) {
    size_t colon_pos = host.find(':');
    return (colon_pos != std::string::npos && colon_pos < host.length() - 1) ? host.substr(colon_pos + 1) : "80";
}

bool isExecutable(const std::string& path) {
    struct stat file_stat;
    return (stat(path.c_str(), &file_stat) == 0) && (file_stat.st_mode & S_IXUSR);
}

// ============================================================================
// CGI ENVIRONMENT & EXECUTION
// ============================================================================

void setupCgiEnvironment(const Client& client, const Location* location) {
    setenv("REQUEST_METHOD", client.getMethod().c_str(), 1);
    setenv("SERVER_PROTOCOL", client.getHttpVersion().c_str(), 1);
    setenv("GATEWAY_INTERFACE", "CGI/1.1", 1);
    setenv("REDIRECT_STATUS", "200", 1); // Necessary for PHP CGI

    std::string request_path = client.getRequestPath();
    std::string script_name = extractScriptName(request_path);
    std::string root = location->getRoot();
    std::string script_filename = root + script_name;

    setenv("SCRIPT_NAME", script_name.c_str(), 1);
    setenv("SCRIPT_FILENAME", script_filename.c_str(), 1);
    setenv("REQUEST_URI", request_path.c_str(), 1);
    setenv("QUERY_STRING", extractQueryString(request_path).c_str(), 1);

    if (client.getMethod() == "POST") {
        setenv("CONTENT_LENGTH", intToString(client.getBody().length()).c_str(), 1);
        setenv("CONTENT_TYPE", client.getContentType().c_str(), 1);
    }

    std::string host = client.getHost();
    setenv("SERVER_NAME", host.substr(0, host.find(':')).c_str(), 1);
    setenv("SERVER_PORT", extractPortFromHost(host).c_str(), 1);
    setenv("SERVER_SOFTWARE", "webserv/1.0", 1);
    
    // You might want to get the actual client IP address if you have it
    setenv("REMOTE_ADDR", "127.0.0.1", 1);
}

void executeCgiScript(const std::string& interpreter, const std::string& script_name) {
    std::string relative_script = script_name;
    if (!relative_script.empty() && relative_script[0] == '/') {
        relative_script = relative_script.substr(1);
    }
    
    char* args[3];
    args[0] = const_cast<char*>(interpreter.c_str());
    args[1] = const_cast<char*>(relative_script.c_str());
    args[2] = NULL;
    
    execve(args[0], args, environ);
}


// ============================================================================
// OUTPUT PARSING & ERROR HANDLING
// ============================================================================

Response parseCgiOutput(const std::string& cgi_output) {
    size_t separator = cgi_output.find("\r\n\r\n");
    if (separator == std::string::npos) {
        separator = cgi_output.find("\n\n");
    }

    Response response(200);
    if (separator != std::string::npos) {
        size_t header_end = separator;
        size_t body_start = separator + (cgi_output[separator] == '\r' ? 4 : 2);
        
        std::string headers_str = cgi_output.substr(0, header_end);
        std::string body = cgi_output.substr(body_start);
        
        parseCgiHeaders(headers_str, response);
        response.setBody(body);
    } else {
        // No headers found, assume it's all body with default content type
        response.setBody(cgi_output, "text/html");
    }
    
    response.addDefaultHeaders();
    return response;
}

void parseCgiHeaders(const std::string& headers, Response& response) {
    std::istringstream stream(headers);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line[line.length() - 1] == '\r') {
            line.erase(line.length() - 1);
        }
        size_t colon_pos = line.find(':');
        if (colon_pos != std::string::npos) {
            std::string key = trim(line.substr(0, colon_pos));
            std::string value = trim(line.substr(colon_pos + 1));
            // Special handling for the Status header from CGI
            if (toLower(key) == "status") {
                int status_code = std::atoi(value.c_str());
                response.setStatus(status_code);
            } else {
                response.addHeader(key, value);
            }
        }
    }
}

Response createCgiErrorResponse(int exit_code, const std::string& cgi_output) {
    Response err(500, "CGI Script Error");
    std::ostringstream body;
    body << "<html><body><h1>500 - CGI Script Error</h1>"
         << "<p>The script exited with code: " << exit_code << "</p>"
         << "<h2>Script Output:</h2><pre>" << cgi_output << "</pre>"
         << "</body></html>";
    err.setBody(body.str(), "text/html");
    err.addDefaultHeaders();
    return err;
}