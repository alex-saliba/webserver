#include "client.hpp"
#include "utils.hpp"

// bool Client::checkRequestPath() {
//     // Check if the request path is valid (starts with /, no spaces, etc.)
//     // and set the request_path variable accordingly.
    
//     size_t start_pos = request_line.find(' '); // Find the first space and move to the next character.
//     if (start_pos == std::string::npos) {
//         std::cerr << "Invalid request line: no path found." << std::endl;
//         return (false); // Invalid request line.
//     }
//     start_pos++; // Move past the space to the start of the path.

//     // Check if the start position is valid.
//     if (start_pos >= request_line.size()) {
//         std::cerr << "Invalid request line: no path found." << std::endl;
//         return (false); // Invalid request line.
//     }

//     size_t end_pos = request_line.find(' ', start_pos); // Find the next space after the path.
//     if (end_pos == std::string::npos) {
//         std::cerr << "Invalid request line: no end of path found." << std::endl;
//         return (false); // Invalid request line.
//     }

//     std::string path = request_line.substr(start_pos, end_pos - start_pos); // Extract the path.
//     path = trim(path); // Remove leading and trailing whitespace. // Can be removed if we don't want to accept HTTP requests with extra spaces.
    
//     if (path.empty() || path[0] != '/') { // .empty() needed in case of request line with "GET  ".
//         std::cerr << "Invalid request path: " << path << std::endl;
//         return (false); // Invalid request path.
//     }
    
//     request_path = path; // Store the valid request path.
//     return (true); // Valid request path.
// }

bool Client::checkRequestPath() {
    // Find the first space to identify the end of the HTTP method.
    size_t start_pos = request_line.find(' ');
    if (start_pos == std::string::npos) {
        std::cerr << "Invalid request line: no path found." << std::endl;
        return (false);
    }
    start_pos++; // Move past the space to the start of the path.

    // Check if the start position is valid.
    if (start_pos >= request_line.size()) {
        std::cerr << "Invalid request line: no path found." << std::endl;
        return (false);
    }

    // Find the next space after the path to identify its end.
    size_t end_pos = request_line.find(' ', start_pos);
    if (end_pos == std::string::npos) {
        std::cerr << "Invalid request line: no end of path found." << std::endl;
        return (false);
    }

    // Extract the raw, potentially encoded path.
    std::string path = request_line.substr(start_pos, end_pos - start_pos);
    path = trim(path); // Remove leading/trailing whitespace.

    if (path.empty() || path[0] != '/') {
        std::cerr << "Invalid request path: " << path << std::endl;
        return (false);
    }
    
    // ✨ DECODE THE URL HERE ✨
    // This is the crucial step to handle special characters.
    request_path = urlDecode(path);

    // Store the now-decoded and valid request path.
    return (true);
}

bool Client::checkRequestMethod() {
    // Check if the request method is valid (GET, POST, PUT, DELETE, etc.)
    // and set the method variable accordingly.
    
    size_t space_pos = request_line.find(' '); // Find the first space character.
    if (space_pos == std::string::npos) {
        std::cerr << "Invalid request line: no space found." << std::endl;
        return (false); // Invalid request line.
    }

    std::string method = request_line.substr(0, space_pos); // Extract the method from the start to the first space.
    
    if (method == "GET" || method == "POST" || method == "PUT" || method == "DELETE" || method == "HEAD") {
        this->method = method; // Store the valid method.
        return (true); // Valid request method.
    } else {
        std::cerr << "Invalid HTTP method: " << method << std::endl;
        return (false); // Invalid request method.
    }
}

bool Client::extractRequestLine() {
    size_t end_of_line = read_buffer.find("\r\n"); // Find the end of the request line.
    if (end_of_line == std::string::npos) {
        std::cerr << "Invalid request line: no end of line found." << std::endl;
        return (false); // Invalid request line.
    }
    request_line = read_buffer.substr(0, end_of_line); // Extract the request line.
    request_line = trim(request_line); // Remove leading and trailing whitespace.
    if (request_line.empty()) {
        std::cerr << "Invalid request line: empty request line." << std::endl;
        return (false); // Invalid request line.
    }
    return (true); // Successfully extracted request line.
}

bool Client::checkHttpVersion() {
    // Check if the HTTP version is valid (HTTP/1.1, HTTP/2.0, etc.)
    // and set the http_version variable accordingly.
    
    size_t first_space = request_line.find(' '); // Find the first space after the method.
    if (first_space == std::string::npos) {
        std::cerr << "Invalid request line: no space after method." << std::endl;
        return (false); // Invalid request line.
    }
    size_t second_space = request_line.find(' ', first_space + 1); // Find the second space after the path.
    if (second_space == std::string::npos) {
        std::cerr << "Invalid request line: no space after path." << std::endl;
        return (false); // Invalid request line.
    }
    // The HTTP version should be after the second space.
    std::string version_str = request_line.substr(second_space + 1); // Extract the version string after the second space.
    version_str = trim(version_str); // Remove leading and trailing whitespace.
    if (version_str.empty()) {
        std::cerr << "Invalid request line: no HTTP version found." << std::endl;
        return (false); // Invalid request line.
    }
    // Check if the version starts with "HTTP/".
    if (version_str.compare(0, 5, "HTTP/") != 0) {
        std::cerr << "Invalid HTTP version: " << version_str << std::endl;
        return (false); // Invalid HTTP version.
    }
    // Check if the version is "HTTP/1.0" or "HTTP/1.1"
    if (version_str != "HTTP/1.0" && version_str != "HTTP/1.1")
    {
        std::cerr << "Invalid HTTP version format: " << version_str << std::endl;
        return (false); // Invalid HTTP version format.
    }

    if (version_str.size() > 8) {
        std::cerr << "Invalid HTTP version format: " << version_str << std::endl;
        return (false); // Invalid HTTP version format.
    }
    http_version = version_str; // Store the valid HTTP version.
    return (true); // Valid HTTP version.
}
    
bool Client::parseRequestLine() {
    // Extract the request line from the read_buffer.
    if (!extractRequestLine()) {
        std::cerr << "Failed to extract request line from read buffer." << std::endl;
        return (false); // Invalid request line.
    }
    
    // Call checkRequestMethod to validate the request method.
    if (!checkRequestMethod()) {
        std::cerr << "Invalid request method in request line: " << request_line << std::endl;
        return (false); // Invalid request method.
    }

    // Call checkRequestPath to validate the request path.
    if (!checkRequestPath()) {
        std::cerr << "Invalid request path in request line: " << request_line << std::endl;
        return (false); // Invalid request path.
    }

    // Call checkHttpVersion to validate the HTTP version.
    if (!checkHttpVersion()) {
        std::cerr << "Invalid HTTP version in request line: " << request_line << std::endl;
        return (false); // Invalid HTTP version.
    }
    return (true);
}
