#include "client.hpp"
#include "utils.hpp"

bool Client::extractBodyString() {
    body.clear(); // Make sure the body is an empty string when starting (in case of multiple requests).

    if (is_content_length_request) {
        size_t headers_end = read_buffer.find("\r\n\r\n");
        if (headers_end == std::string::npos) {
            std::cerr << "Error could not find the end of the headers." << std::endl;
            return (false);
        }
        size_t body_start = headers_end + 4; // Skip past the \r\n\r\n.
        if (read_buffer.size() < body_start + content_length) {
            std::cerr << "Error:read_buffer does not contain enough characters." << std::endl;
            return (false);
        }
        body = read_buffer.substr(body_start, content_length);
        return (true);
    }

    if (is_transfer_encoding_request) {
        // store the chunks inside  the body
        // store the body bytes only, not storing the chunk sizes
        size_t headers_end = read_buffer.find("\r\n\r\n");
        if (headers_end == std::string::npos) {
            std::cerr << "Error could not find the end of the headers." << std::endl;
            return (false);
        }
        size_t pos = headers_end + 4; // Skip past the \r\n\r\n of the headers_end to body start.

        while (true) {
            size_t line_end = read_buffer.find("\r\n", pos); // Searches read_buffer starting at index pos for the first occurrence of the CRLF sequence.
            if (line_end == std::string::npos) {
                std::cerr << "Malformed request." << std::endl;
                return (false); // Incomplete size line.
            }

            std::string chunk_size_str = read_buffer.substr(pos, line_end - pos);
            size_t chunk_size = 0;

            try {
                char *end;
                chunk_size = std::strtoul(chunk_size_str.c_str(), &end, 16);
                if (*end != '\0') {
                   throw std::runtime_error("Chunk size is not a valid number: '" + chunk_size_str + "'");
                }

            } catch (const std::exception &e) {
                std::cerr << "Error: Invalid chunk size: " << e.what() << std::endl;
                return (false); // Invalid chunk size.
            }
            pos = line_end + 2; // Move past \r\n.

            if (read_buffer.size() < pos + chunk_size + 2) {
                std::cerr << "Error: position does not exist" << std::endl;
                return (false); // chunk data + \r\n not fully received yet
            }

            // Concatenate the number of bytes of the chunk to the body string.
            if (chunk_size != 0) {
                body += read_buffer.substr(pos, chunk_size); // Append a string of chunk_size to the body string.
            }

            pos += chunk_size; // Skip chunk data.

            if (chunk_size != 0 && read_buffer.substr(pos, 2) != "\r\n") {
                std::cerr << "Error: Malformed chunk ending." << std::endl;
                return (false); // Malformed chunk ending.
            }
            
            if (chunk_size != 0) {
                pos += 2; // Skip trailing \r\n.
            }

            if (chunk_size == 0) {
                // Case 1: No trailers.
                if (read_buffer.substr(pos, 2) == "\r\n") {
                    return (true); // Complete, no trailers.
                }
                // Case 2 There are trailers.
                size_t trailers_end = read_buffer.find("\r\n\r\n", pos);
                return (trailers_end != std::string::npos); // If trailers_end is found, we return true.
            }
        }
		return (true);
    }
    return (false);
}

bool Client::parseBody() {
	// AJOUTER AU DÉBUT :
    // Si pas de Content-Length ni Transfer-Encoding, pas de body à parser
	if (!is_content_length_request && !is_transfer_encoding_request) {
        body.clear(); // Pas de body
        return (true);
    }
    if (!extractBodyString()) { // Extract body from read_buffer.
        std::cerr << "Error: Failed to extract body from read buffer." << std::endl;
        return (false);
    }
    // Do we need to parse the body string depending on the types of formats?

    return (true);
}
