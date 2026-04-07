// #include "client.hpp"
// #include "utils.hpp"

// Client::Client() {}

// Client::Client(int client_fd)
// :  client_fd(client_fd), 
//     invalid_http_request(false), 
//     http_error_status_code(200), 
//     http_status_message("OK"), 
//     is_content_length_request(false), 
//     is_transfer_encoding_request(false),
// 	expected_content_length(0),    
// 	bytes_sent(0),       // AJOUTER
//     response_ready(false)    // AJOUTER
	
//     // OTHER MEMBER VARIABLES TO ADD?
// { 
//     // Constructor body (if needed).
// }

// Client::~Client()  {} // Destructor.

// std::string &Client::getReadBuffer() {
//     // ANY CHECKS OF ARGUMENT VALUES NEEDED TO AVOID BUGS?
//     return (read_buffer);
// }

// // size_t &Client::getTotalBytesReceived() {
// //     return (total_bytes_received);
// // }


// void Client::appendToReadBuffer(const char *data, size_t len) {
//     read_buffer.append(data, len);
// }

// bool Client::isBufferTooLarge() const {
//     // Limite de sécurité absolue (contre DoS)
//     const size_t ABSOLUTE_MAX = 50 * 1024 * 1024; // 50MB absolu
    
//     if (read_buffer.size() > ABSOLUTE_MAX) {
//         std::cerr << "[SECURITY] Buffer exceeds absolute limit: " 
//                   << read_buffer.size() << " > " << ABSOLUTE_MAX << std::endl;
//         return true;
//     }

// 	        // 2. Check préventif si on connaît la taille finale
//     if (expected_content_length > 0 && expected_content_length > ABSOLUTE_MAX) {
//         return true; // Reject dès le début !
//     }
    
//     return false; // Laisser les vérifications spécifiques se faire ailleurs
// }

// // requestHandler function which will generate a HTTP Response for the client.
// // DECIDES which response to generate based on parse outcome 
// // (200 OK, 404 Not Found, 400 Bad Request, etc.) based on:
// // The HTTP method (GET, POST, etc.),
// // The parsed path (/index.html, etc.),
// // The request's validity,
// // The server config or route rules.


// // TO-DO's
// // 1. Check if I need content-type header.
// // [NEW] Store content-type header in member variable.
// // 4. Test with an http request.
// // 5. Fix "stoul".



// // Called after isHttpRequestComplete returns true.
// bool Client::parseHttpRequest() {

//     // We know the HTTP request is complete. So we know we have headers and a body (if any).
//     // Extract the request line from the read_buffer.
//     if (!parseRequestLine()) {
//         invalid_http_request = true; // Set error flag.
//         http_error_status_code = 400; // Bad Request.
//         http_status_message = "Bad Request"; // Set status message.
//         return (false); // Invalid request line.
//     }

//     // At this point, we have a valid request line with method, path, and HTTP version.
//     // Now we can parse the headers and body if present.
//     if (!parseHeaders()) {
//         invalid_http_request = true; // Set error flag.
//         http_error_status_code = 400; // Bad Request.
//         http_status_message = "Bad Request"; // Set status message.
//         return (false); // Invalid headers.
//     }

//     // parse the body if any.
//     if (!parseBody()) {
//         invalid_http_request = true; // Set error flag.
//         http_error_status_code = 400; // Bad Request.
//         http_status_message = "Bad Request"; // Set status message.
//         return (false); // Invalid body.
//     }
//     // Erase the previous request from the read_buffer?
//     return (true);
// }

// bool Client::isContentLengthRequestComplete(size_t headers_end, const std::string &headers) const {
//     try {
//         size_t content_length = getContentLength(headers);
//         if (read_buffer.size() >= (headers_end + 4) + content_length) {
//             return (true);
//         } else {
//             return (false);
//         }
//     } catch (const std::exception &e) {
//         std::cerr << "Invalid Content-Length: " << e.what() << std::endl;
//         return (true);  // So the parser can generate a 400 error response.
//     }
// }

// size_t Client::getContentLength(const std::string &headers) const {
//     std::istringstream stream(headers); // creates a stream we can use for getline().
//     std::string line;
//     std::string key = "Content-Length:";
    
//     while (getline(stream, line)) {
//         if (line.compare(0, key.size(), key) == 0) { // if line matches the key "Content-Length:".
//             std::string value = trim(line.substr(key.size())); // (" 12345") gives us a substring starting from the index of the size.

//             char *end;
//             unsigned long result = std::strtoul(value.c_str(), &end, 10); // convert string to size_t (unsigned long).
//             if (*end != '\0') {
//                 throw std::runtime_error("Content-Length is not a valid number: '" + value + "'");
//             }
//             return static_cast<size_t>(result);
//         }
//     }
//     throw std::runtime_error("Content-Length header not found");
// }

// bool Client::isChunkedRequestComplete(size_t pos) const {
//     while (true) {
//             size_t line_end = read_buffer.find("\r\n", pos); // Searches read_buffer starting at index pos for the first occurrence of the CRLF sequence.
//             if (line_end == std::string::npos) {
//                 return (false); // Incomplete size line.
//             }
//             std::string chunk_size_str = read_buffer.substr(pos, line_end - pos);
//             size_t chunk_size = 0;

//             try {
//                 char *end;
//                 chunk_size = std::strtoul(chunk_size_str.c_str(), &end, 16);
//                 if (*end != '\0') {
//                     throw std::runtime_error("Chunk size is not a valid number: '" + chunk_size_str + "'");
//                 }
//             } catch (const std::exception &e) {
//                 std::cerr << "Invalid Chunk size: " << e.what() << std::endl;
//                 return (true);  // So the parser can generate a 400 error response.
//             }

//             pos = line_end + 2; // Move past \r\n.

//             if (read_buffer.size() < pos + chunk_size + 2)
//                 return (false); // chunk data + \r\n not fully received yet

//             pos += chunk_size; // Skip chunk data.

//             if (chunk_size != 0 && read_buffer.substr(pos, 2) != "\r\n")
//                 return (true); // Malformed chunk ending.
            
//             if (chunk_size != 0) {
//                 pos += 2; // Skip trailing \r\n.
//             }

//             if (chunk_size == 0) {
//                 // Case 1: No trailers.
//                 if (read_buffer.substr(pos, 2) == "\r\n") {
//                     return (true); // Complete, no trailers.
//                 }

//                 // Case 2 There are trailers.
//                 size_t trailers_end = read_buffer.find("\r\n\r\n", pos);
//                 return (trailers_end != std::string::npos); // If trailers_end is found, we return true.
//             }
//     }
// }

// bool Client::isHttpRequestComplete() const {
//     size_t headers_end = read_buffer.find("\r\n\r\n"); // Index of first \r character.
//     if (headers_end == std::string::npos) { // End of headers not yet received.
//         return (false);
//     }
    
//     std::string headers = read_buffer.substr(0, headers_end);
//     std::string lower_headers = toLower(headers); // Lowercase copy for .find() to be case insensitive.

//     if (lower_headers.compare(0, 4, "get ") == 0 || lower_headers.compare(0, 5, "head ") == 0) {
//         return (true); // Header-only requests.
//     }
//     size_t body_start = headers_end + 4;
    
//     if (lower_headers.find("content-length:") != std::string::npos) { // Found "Content-Length:" string.
//         if (!isContentLengthRequestComplete(headers_end, headers)) {
//             return (false);
//         }
//     }

//     if (lower_headers.find("transfer-encoding: chunked") != std::string::npos) { // Found "Transfer-Encoding: chunked" string.
//         size_t pos = body_start;

//         if (!isChunkedRequestComplete(pos)) {
//                 return (false);
//         } 
//     }
//     return (true); // Malformed request: Headers received, but don't contain "content-length: " nor "transfer-encoding: chunked".    
// }

// // Getters pour accéder aux données parsées de la requête HTTP
// const std::string& Client::getMethod() const {
// 	return method;
// }

// const std::string& Client::getRequestPath() const {
// 	return request_path;
// }

// const std::string& Client::getHttpVersion() const {
// 	return http_version;
// }
// const std::string& Client::getHost() const {
// 	return host;
// }

// const std::string& Client::getBody() const {
// 	return body;
// }

// // Getters pour l'état de la requête
// bool Client::hasInvalidRequest() const {
// 	return invalid_http_request;
// }

// int Client::getErrorStatusCode() const {
// 	return http_error_status_code;
// }

// const std::string& Client::getErrorMessage() const {
// 	return http_status_message;
// }

// // Méthodes pour gérer l'envoi des réponses
// void Client::setResponseToSend(const std::string& response) {
// 	response_to_send = response;
//     bytes_sent = 0;
//     response_ready = true;
// }

// bool Client::hasResponseToSend() const {
// 	return response_ready && !response_to_send.empty();
// }

// bool Client::isResponseFullySent() const {
// 	return bytes_sent >= response_to_send.size();
// }

// bool Client::sendPendingResponse(int fd) {
// 	if (!hasResponseToSend() || isResponseFullySent()) {
//         return true;  // Rien à envoyer ou déjà tout envoyé
// 	}
// 	// Envoyer depuis la position bytes_sent
//     const char* data = response_to_send.c_str() + bytes_sent;
//     size_t remaining = response_to_send.size() - bytes_sent;
    
//     ssize_t sent = send(fd, data, remaining, 0);
    
//     if (sent > 0) {
//         bytes_sent += sent;
//         return isResponseFullySent();  // True si tout est envoyé
//     } else if (sent == -1) {
//         if (errno == EAGAIN || errno == EWOULDBLOCK) {
//             return false;  // Buffer plein, réessayer plus tard
//         } else {
//             // Erreur grave
//             std::cerr << "Error sending response: " << strerror(errno) << std::endl;
//             return true;  // Considérer comme "fini" pour nettoyer
//         }
//     }
    
//     return false;  // sent == 0, connexion fermée
// }

// void Client::clearSentResponse() {
// 	response_to_send.clear();
//     bytes_sent = 0;
//     response_ready = false;
// }

// const std::string& Client::getContentType() const {
//     std::multimap<std::string, std::string>::const_iterator it = parsed_headers.find("content-type");
//     if (it != parsed_headers.end()) {
//         return it->second;
//     }
//     static const std::string empty = "text/plain"; // Défaut
//     return empty;
// }


// size_t Client::calculateRequestSize() const {
//     size_t headers_end = read_buffer.find("\r\n\r\n");
//     if (headers_end == std::string::npos) {
//         return 0; // Pas de requête complète
//     }
    
//     size_t total_size = headers_end + 4; // Headers + \r\n\r\n
    
//     // Ajouter la taille du body si nécessaire
//     if (is_content_length_request) {
//         total_size += content_length;
//     } else if (is_transfer_encoding_request) {
//         // Pour chunked, calculer la taille totale
//         size_t pos = headers_end + 4;
        
//         while (pos < read_buffer.size()) {
//             size_t line_end = read_buffer.find("\r\n", pos);
//             if (line_end == std::string::npos) break;
            
//             std::string chunk_size_str = read_buffer.substr(pos, line_end - pos);
//             size_t chunk_size = 0;
            
//             try {
//                 char *end;
//                 chunk_size = std::strtoul(chunk_size_str.c_str(), &end, 16);
//                 if (*end != '\0') break;
//             } catch (...) {
//                 break;
//             }
            
//             pos = line_end + 2; // Skip \r\n après taille
//             pos += chunk_size;  // Skip données du chunk
            
//             if (chunk_size == 0) {
//                 // Chunk final (0\r\n\r\n)
//                 if (pos + 2 <= read_buffer.size()) {
//                     total_size = pos + 2;
//                     break;
//                 }
//                 // Avec trailers
//                 size_t trailers_end = read_buffer.find("\r\n\r\n", pos);
//                 if (trailers_end != std::string::npos) {
//                     total_size = trailers_end + 4;
//                     break;
//                 }
//             } else {
//                 // Skip \r\n après données du chunk
//                 if (pos + 2 <= read_buffer.size()) {
//                     pos += 2;
//                 }
//             }
//         }
//     }
    
//     return total_size;
// }

// void Client::clearProcessedRequest() {
//     size_t request_size = calculateRequestSize();
//     if (request_size > 0 && request_size <= read_buffer.size()) {
//         read_buffer.erase(0, request_size);
        
//         // Reset des variables de parsing pour la prochaine requête
//         method.clear();
//         request_path.clear();
//         http_version.clear();
//         host.clear();
//         body.clear();
//         headers.clear();
//         request_line.clear();
//         raw_headers.clear();
//         parsed_headers.clear();
        
//         is_content_length_request = false;
//         is_transfer_encoding_request = false;
//         content_length = 0;
//         invalid_http_request = false;
//         http_error_status_code = 200;
//         http_status_message = "OK";
        
//     }
// }


// bool Client::isContentLengthRequest() const { 
// 	return is_content_length_request;
// }

// bool Client::isTransferEncodingRequest() const {
// 	return is_transfer_encoding_request;
// }

// size_t Client::getContentLength() const {
// 	return content_length;
// }

#include "client.hpp"
#include "utils.hpp"
#include <sys/socket.h> // For send()
#include <cerrno>       // For errno

Client::Client()
: client_fd(-1),
  invalid_http_request(false),
  http_error_status_code(200),
  http_status_message("OK"),
  is_content_length_request(false),
  is_transfer_encoding_request(false),
  expected_content_length(0),
  bytes_sent(0),
  response_ready(false)
{}

Client::Client(int client_fd)
: client_fd(client_fd),
  invalid_http_request(false),
  http_error_status_code(200),
  http_status_message("OK"),
  is_content_length_request(false),
  is_transfer_encoding_request(false),
  expected_content_length(0),
  bytes_sent(0),
  response_ready(false)
{}

Client::~Client() {}

// *** ADDED THIS FUNCTION ***
int Client::getClientFd() const {
    return client_fd;
}

std::string &Client::getReadBuffer() {
    return read_buffer;
}

void Client::appendToReadBuffer(const char *data, size_t len) {
    read_buffer.append(data, len);
}

bool Client::isBufferTooLarge() const {
    const size_t ABSOLUTE_MAX = 50 * 1024 * 1024; // 50MB absolute
    if (read_buffer.size() > ABSOLUTE_MAX) {
        std::cerr << "[SECURITY] Buffer exceeds absolute limit: "
                  << read_buffer.size() << " > " << ABSOLUTE_MAX << std::endl;
        return true;
    }
    if (expected_content_length > 0 && expected_content_length > ABSOLUTE_MAX) {
        return true;
    }
    return false;
}

bool Client::parseHttpRequest() {
    if (!parseRequestLine()) {
        invalid_http_request = true;
        http_error_status_code = 400;
        http_status_message = "Bad Request";
        return false;
    }
    if (!parseHeaders()) {
        invalid_http_request = true;
        http_error_status_code = 400;
        http_status_message = "Bad Request";
        return false;
    }
    if (!parseBody()) {
        invalid_http_request = true;
        http_error_status_code = 400;
        http_status_message = "Bad Request";
        return false;
    }
    return true;
}

bool Client::isContentLengthRequestComplete(size_t headers_end, const std::string &headers) const {
    try {
        size_t length = getContentLength(headers);
        return read_buffer.size() >= (headers_end + 4) + length;
    } catch (const std::exception &e) {
        std::cerr << "Invalid Content-Length: " << e.what() << std::endl;
        return true;
    }
}

size_t Client::getContentLength(const std::string &headers) const {
    std::istringstream stream(headers);
    std::string line;
    std::string key = "Content-Length:";
    
    while (getline(stream, line)) {
        if (toLower(line).compare(0, key.size(), key) == 0) {
            std::string value = trim(line.substr(key.size()));
            char *end;
            unsigned long result = std::strtoul(value.c_str(), &end, 10);
            if (*end != '\0') {
                throw std::runtime_error("Content-Length is not a valid number: '" + value + "'");
            }
            return static_cast<size_t>(result);
        }
    }
    throw std::runtime_error("Content-Length header not found");
}

bool Client::isChunkedRequestComplete(size_t pos) const {
    while (true) {
        size_t line_end = read_buffer.find("\r\n", pos);
        if (line_end == std::string::npos) return false;
        
        std::string chunk_size_str = read_buffer.substr(pos, line_end - pos);
        size_t chunk_size;
        try {
            char *end;
            chunk_size = std::strtoul(chunk_size_str.c_str(), &end, 16);
            if (*end != '\0' && *end != ';') throw std::runtime_error("Invalid chunk size format");
        } catch (const std::exception &e) {
            return true; // Let parser handle bad request
        }

        pos = line_end + 2;
        if (read_buffer.size() < pos + chunk_size + 2) return false;

        if (chunk_size == 0) {
            return read_buffer.find("\r\n", pos) != std::string::npos;
        }

        pos += chunk_size + 2; // Skip chunk data and its trailing CRLF
    }
}

bool Client::isHttpRequestComplete() const {
    size_t headers_end = read_buffer.find("\r\n\r\n");
    if (headers_end == std::string::npos) return false;

    std::string headers = read_buffer.substr(0, headers_end);
    std::string lower_headers = toLower(headers);

    if (lower_headers.find("transfer-encoding: chunked") != std::string::npos) {
        return isChunkedRequestComplete(headers_end + 4);
    }
    if (lower_headers.find("content-length:") != std::string::npos) {
        return isContentLengthRequestComplete(headers_end, headers);
    }
    
    // For methods that don't need a body
    return true;
}

const std::string& Client::getMethod() const { return method; }
const std::string& Client::getRequestPath() const { return request_path; }
const std::string& Client::getHttpVersion() const { return http_version; }
const std::string& Client::getHost() const { return host; }
const std::string& Client::getBody() const { return body; }

bool Client::hasInvalidRequest() const { return invalid_http_request; }
int Client::getErrorStatusCode() const { return http_error_status_code; }
const std::string& Client::getErrorMessage() const { return http_status_message; }

void Client::setResponseToSend(const std::string& response) {
    response_to_send = response;
    bytes_sent = 0;
    response_ready = true;
}

bool Client::hasResponseToSend() const { return response_ready && !response_to_send.empty(); }
bool Client::isResponseFullySent() const { return bytes_sent >= response_to_send.size(); }

bool Client::sendPendingResponse(int fd) {
    if (!hasResponseToSend() || isResponseFullySent()) return true;

    const char* data = response_to_send.c_str() + bytes_sent;
    size_t remaining = response_to_send.size() - bytes_sent;
    
    ssize_t sent = send(fd, data, remaining, 0);
    
    if (sent > 0) {
        bytes_sent += sent;
        return isResponseFullySent();
    }
    if (sent == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return false; // Buffer full, try again later
        }
        std::cerr << "Error sending response: " << strerror(errno) << std::endl;
        return true; // Consider it "finished" to allow cleanup
    }
    return false; // sent == 0 means connection closed
}

void Client::clearSentResponse() {
    response_to_send.clear();
    bytes_sent = 0;
    response_ready = false;
}

const std::string& Client::getContentType() const {
    std::multimap<std::string, std::string>::const_iterator it = parsed_headers.find("content-type");
    if (it != parsed_headers.end()) {
        return it->second;
    }
    static const std::string empty = "text/plain"; // Default
    return empty;
}

size_t Client::calculateRequestSize() const {
    size_t headers_end = read_buffer.find("\r\n\r\n");
    if (headers_end == std::string::npos) return 0;
    
    size_t total_size = headers_end + 4;
    
    if (is_content_length_request) {
        total_size += content_length;
    } else if (is_transfer_encoding_request) {
        size_t pos = total_size;
        while (pos < read_buffer.size()) {
            size_t line_end = read_buffer.find("\r\n", pos);
            if (line_end == std::string::npos) break;
            
            std::string chunk_size_str = read_buffer.substr(pos, line_end - pos);
            size_t chunk_size = std::strtoul(chunk_size_str.c_str(), NULL, 16);
            
            pos = line_end + 2 + chunk_size + 2; // size_line + CRLF + chunk_data + CRLF
            
            if (chunk_size == 0) {
                total_size = pos;
                // Handle trailers if any
                size_t trailers_end = read_buffer.find("\r\n\r\n", pos);
                if (trailers_end != std::string::npos) {
                    total_size = trailers_end + 4;
                }
                break;
            }
        }
    }
    return total_size;
}

void Client::clearProcessedRequest() {
    size_t request_size = calculateRequestSize();
    if (request_size > 0 && request_size <= read_buffer.size()) {
        read_buffer.erase(0, request_size);
    }
    
    method.clear();
    request_path.clear();
    http_version.clear();
    host.clear();
    body.clear();
    headers.clear();
    request_line.clear();
    raw_headers.clear();
    parsed_headers.clear();
    
    is_content_length_request = false;
    is_transfer_encoding_request = false;
    content_length = 0;
    invalid_http_request = false;
    http_error_status_code = 200;
    http_status_message = "OK";
}

bool Client::isContentLengthRequest() const { return is_content_length_request; }
bool Client::isTransferEncodingRequest() const { return is_transfer_encoding_request; }
size_t Client::getContentLength() const { return content_length; }