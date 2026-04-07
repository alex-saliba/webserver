#include "client.hpp"
#include "utils.hpp"

bool Client::extractHeadersString() {
    // Extract headers from the read_buffer after the request line.
    
    size_t headers_start = read_buffer.find("\r\n"); // Find the end of the request line.
    if (headers_start == std::string::npos) {
        std::cerr << "Invalid request line: no end of line found." << std::endl;
        return (false); // Invalid request line.
    }
    
    // Find the end of the headers by looking for the double CRLF sequence.
    size_t headers_end = read_buffer.find("\r\n\r\n"); // Find the end of headers.
    if (headers_end == std::string::npos) {
        std::cerr << "Headers not complete in read buffer." << std::endl;
        return (false); // Headers not complete.
    }

    if (headers_end == headers_start) {
        headers = read_buffer.substr(headers_start, headers_end - headers_start); // empty headers should be an empty string.
        return (true);
    }

    // If we do headers_start += 2 when it's equal to headers_end, we get undef. behaviour negative argument in .subtr()
    headers_start += 2; // Move past the \r\n to the start of headers.
    
    // Extract headers substring from read_buffer.
    headers = read_buffer.substr(headers_start, headers_end - headers_start); // Extract headers substring.
    return (true); // Successfully returns headers string.
}

bool Client::parseHeadersString() {
    // If the headers are an empty string.
    if (headers.empty()) {
        return (true);
    }

	raw_headers.clear();

    std::istringstream stream(headers);
    std::string line;

    while (getline(stream, line)) {

        // Remove possible trailing '\r'.
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }

        // Find the colon ":".
        size_t colon_pos = line.find(":");
        if (colon_pos == std::string::npos) {
            std::cerr << "Invalid header: Failed to find colon in header key-value pair" << std::endl;
            return (false);
        }

        // Create key & value trimmed strings.
        std::string key = trim(line.substr(0, colon_pos));
        std::string value = trim(line.substr(colon_pos + 1));
        
        // Convert the key string to lowercase.
        key = toLower(key);

		// If the key already exists.
		// std::multimap<std::string, std::string>::iterator existing = raw_headers.find(key);
		// if (existing != raw_headers.end()) {
		// 	// Compter combien on en a déjà
		// 	size_t count = raw_headers.count(key);
			
		// 	if (key == "content-length" && count >= 1) {
		// 		std::cerr << "Invalid headers: Duplicate 'content-length' header not allowed." << std::endl;
		// 		return (false);
		// 	}
			
		// 	if (key == "host" && count >= 1) {
		// 		std::cerr << "Invalid headers: Duplicate 'host' header not allowed." << std::endl;
		// 		return (false);
		// 	}
		// }
        // If the key already exists.
        if (raw_headers.find(key) != raw_headers.end()) {
            if (key == "content-length") {
                // Duplicated content-length not allowed.
                std::cerr << "Invalid headers: Duplicate 'content-length' header not allowed." << std::endl;
                return (false);
            }
            
            if (key == "host") {
                // Duplicated host header not allowed.
                std::cerr << "Invalid headers: Duplicate 'host' header not allowed." << std::endl;
                return (false);
            }
        }
        // Store the key-value pair in the raw_headers multimap.
        raw_headers.insert(std::pair<std::string, std::string>(key, value)); // This will add duplicates in multimap.
    }
    return (true);
}

bool Client::checkRequiredHeadersExist() {
    // Check the multimap for the required headers: host, content-length or transfer-encoding.
    // Set the host and boolean flags member variables.

    std::multimap<std::string, std::string>::iterator it = raw_headers.find("host");
    if (it == raw_headers.end()) {
        std::cerr << "Error: Headers do not contain a host header." << std::endl;
        return (false);
    }

    // Set the is_content_length_request boolean.
    if (raw_headers.find("content-length") != raw_headers.end()) {
        is_content_length_request = true;
    }

    // Set the is_chunked_request boolean.
    if (raw_headers.find("transfer-encoding") != raw_headers.end()) {
        is_transfer_encoding_request = true;
    }

    // Check that both don't exist at the same time. // NOTE: RFC says "content-length" must be ignored in this case.
    if (is_content_length_request && is_transfer_encoding_request) {
        std::cerr << "Error: headers contain both content-length and transfer-encoding headers." << std::endl;
        return (false);
    }

    // Check if  both don't exist. // NOTE: RFC says "content-length" must be ignored in this case.
    // if (!is_content_length_request && !is_transfer_encoding_request) {
        // std::cerr << "Error: headers do not contain either content-length or transfer-encoding headers." << std::endl;
        // return (false);
    // }
    // PAR CETTE NOUVELLE LOGIQUE :
    // Check that both don't exist at the same time (si les deux existent, c'est une erreur)
    // if (is_content_length_request && is_transfer_encoding_request) {
    //     std::cerr << "Error: headers contain both content-length and transfer-encoding headers." << std::endl;
    //     return (false);
    // }

    // Pour GET et HEAD, Content-Length/Transfer-Encoding ne sont PAS obligatoires
    // On va vérifier ça dans la fonction appelante selon la méthode HTTP
    
    return (true);
}

bool isValidUnsignedLong(const std::string& s, unsigned long& result) {
    if (s.empty()) {
        std::cerr << "Error: string is empty." << std::endl;
        return (false);
    }

    // Make sure all characters are digits.
    for (std::string::const_iterator it = s.begin(); it != s.end(); ++it) {
        if (!std::isdigit(*it)) {
            std::cerr << "Error: not all string characters are digits." << std::endl;
            return (false);
        }
    }
    
    char* endptr;
    result = std::strtoul(s.c_str(), &endptr, 10);

    // Check if the whole string was parsed.
    if (*endptr != '\0') {
        std::cerr << "Error: not all the string contained digits." << std::endl;
    }
    return (true);
}

bool Client::isHostValueValid() {
    std::multimap<std::string, std::string>::const_iterator it;
    // 1. Check Host header value is not empty (required in HTTP/1.1).
    it = parsed_headers.find("host");
    if (it == parsed_headers.end() || it->second.empty()) {
        std::cerr << "Error: Host header value is empty." << std::endl;
        return (false);
    }
    // Set the host member variable to the value of the host key.
    host = it->second;
    return (true);
}

bool Client::isContentLengthValueValid() {
    std::multimap<std::string, std::string>::const_iterator it;
    it = parsed_headers.find("content-length");
    if (it == parsed_headers.end()) {
        std::cerr << "Error: content-length header does not exist." << std::endl;
        return (false);
    }

    unsigned long temp;
        if (!isValidUnsignedLong(it->second, temp)) {
            std::cerr << "Error: content-length value is not a valid number" << std::endl;
            return (false); // Not a valid number
        }
        // Valid, so assign result of strtoul to content_length member variable.
        content_length = temp;
        return (true);
    }

    bool Client::isTransferEncodingValueValid() {
    std::multimap<std::string, std::string>::const_iterator it;
    it = parsed_headers.find("transfer-encoding");
    if (it == parsed_headers.end()) {
            std::cerr << "Error: transfer-encoding header does not exist." << std::endl;
            return (false);
        }

        // Check that the last value of comma separated values is "chunked".
        std::pair<std::multimap<std::string, std::string>::const_iterator,
        std::multimap<std::string, std::string>::const_iterator> range;

        range = parsed_headers.equal_range("transfer-encoding");
        bool found_valid_chunked = false;

        for (std::multimap<std::string, std::string>::const_iterator i = range.first; i != range.second; ++i) {
            std::string value = i->second;
            std::vector<std::string> encodings; // temporary vector

            // Split by commas.
            std::istringstream iss(value);
            std::string token;
            while (std::getline(iss, token, ',')) {
                token = trim(token);
                if (!token.empty())
                encodings.push_back(token);
            }

            // Check if the last encoding is "chunked".
            if (!encodings.empty() && encodings.back() == "chunked") {
                found_valid_chunked = true;
                break;
            }
        }
        
        if (!found_valid_chunked) {
            std::cerr << "Error: 'chunked' must be the final transfer-encoding value." << std::endl;
            return (false);
        }
        return (true);
    }
    
    bool Client::checkRequiredHeadersValuesValid() {
        // Check values host is not empty, content-length is a number & transfer-encoding line says "chunked".
        // Check the multimap for each key-value.
        
        if (!isHostValueValid()) {
        return (false);
    }

    // 2.  Check the content-length value is a valid unsigned integer.
    if (is_content_length_request) {
        if (!isContentLengthValueValid()) {
            return (false);
        }
    }

    // 3.  Check the transfer-encoding header value is "chunked".
    if (is_transfer_encoding_request) {
        
        if (!isTransferEncodingValueValid()) {
            return (false);
        }
    }
    return (true);
}

bool Client::buildNormalizedHeadersMap() {
    // Add each value of the raw_headers multimap into the new multimap.
    try {
        // Define keys that should not be combined in a Set (unique values).
        std::set<std::string> no_combine_keys;
        no_combine_keys.insert("content-length");
        no_combine_keys.insert("set-cookie");

        // Create temporary std::map to store the combined headers.
        std::map<std::string, std::string> combined_headers;
        
        // Iterate over the multimap raw_headers.
        std::multimap<std::string, std::string>::const_iterator it;
        for (it = raw_headers.begin(); it != raw_headers.end(); ++it) {
            
            // retrieve each key value pair.
            std::string key = it->first;
            std::string value = it->second;
            
            // Check if the key of the current pair is equal to a value inside the set.
            if (no_combine_keys.find(key) != no_combine_keys.end()) {
                // If found, add directly to the new multimap.
                parsed_headers.insert(std::make_pair(key, value));
            } else {
                // Else, we know it's a key with a value need to combine.
                if (combined_headers.find(key) == combined_headers.end()) {
                    // If key not found in the map combined_headers.
                    // Add the key value to the map combined_headers.
                    combined_headers[key] = value;
                } else {
                    // Concatenate current value with the previous value.
                    combined_headers[key] += ", " + value;
                }
            }
        }

        // Iterate over the map combined_headers.
        std::map<std::string, std::string>::const_iterator it2;
        for (it2 = combined_headers.begin(); it2 != combined_headers.end(); ++it2) {
            // Insert each element of combined_headers into the multimap parsed_headers.
            parsed_headers.insert(std::make_pair(it2->first, it2->second));
        }
        return (true);
    } catch (const std::exception& e) {
        std::cerr << "Error Normalized Headers: " << e.what() << std::endl;
        return (false);
    } catch (...) {
        std::cerr << "Error Normalized Headers: unknown error" << std::endl;
        return (false);
    }
}

bool Client::parseHeaders() {
    
    if (!extractHeadersString()) { // Extract headers from read_buffer.
        std::cerr << "Error: Failed to extract headers from read buffer." << std::endl;
        return (false); // Invalid headers.
    }
    
    // Store the headers line by line inside the std::map with key value
    // Call parseHeadersString to validate the headers & store them inside the std::multimap.
    if (!parseHeadersString()) { 
        std::cerr << "Error: Failed to parse the headers from the extracted headers string." << std::endl;
        return (false);
    }
    
    // Check that the headers_multimap contains either a valid content-length or transfer-encoding header.
    if (!checkRequiredHeadersExist()) {
        std::cerr << "Error: Required headers are missing (content-length or transfer-encoding)." << std::endl;
        return (false);
    }
    
    // Combine the required duplicate fields and create a final normalized multimap.
    if (!buildNormalizedHeadersMap()) {
        std::cerr << "Error: Failed to build final normalized headers multimap." << std::endl;
        return (false);
    }
    
    // Check values host, content-length, transfer-encoding exist & are valid.
    if (!checkRequiredHeadersValuesValid()) {
        std::cerr << "Error: Required headers do not contain valid values. (content-length or transfer-encoding)." << std::endl;
        return (false);
    }
	expected_content_length = getContentLength();
    return (true);
}
