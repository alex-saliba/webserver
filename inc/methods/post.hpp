#ifndef POST_HPP
#define POST_HPP

#include "response.hpp"
#include "client.hpp"
#include "server.hpp"
#include "utils.hpp"
#include <string>
#include <vector>
#include <map>

/**
 * Structure to hold parsed multipart form data
 * Contains both file uploads and form fields
 */
struct MultipartPart {
    std::string key;        // Field name (e.g., "avatar")
    std::string filename;    // Original filename (empty for form fields)
    std::string contentType; // MIME type (e.g., "image/jpeg")
    std::string data;        // Raw content data
    bool isFile;            // True if this part represents a file upload
    
    MultipartPart() : isFile(false) {}
};

// ============================================================================
// MAIN ENTRY POINT
// ============================================================================

Response handlePostRequest(const Client& client, const Server& server);

// ============================================================================
// UPLOAD HANDLERS
// ============================================================================

Response handleSimpleUpload(const Location* location, const std::string& body, const std::string& contentType);
Response handleMultipartUpload(const Location* location, const std::string& body, const std::string& contentType);

// ============================================================================
// MULTIPART PARSING FUNCTIONS
// ============================================================================

MultipartPart parseMultipartPart(const std::string& part_data);
void parsePartHeaders(const std::string& headers, MultipartPart& part);
void parseContentDisposition(const std::string& line, MultipartPart& part);

// ============================================================================
// FILE OPERATIONS
// ============================================================================

bool saveFile(const std::string& path, const std::string& content);
std::string generateSafeFilename(const std::string& uploadPath, const std::string& originalFilename);
std::string generateUniqueFilename(const std::string& contentType);

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

std::string getExtensionFromContentType(const std::string& contentType);
std::map<std::string, std::string> createExtMap();
std::string extractFileExtension(const std::string& filename);
std::string extractBaseName(const std::string& filename);
std::string getCurrentTimestamp();

#endif