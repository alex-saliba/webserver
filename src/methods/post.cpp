#include "methods/post.hpp"
#include <fstream>          // std::ofstream
#include <iostream>         // std::cout, std::cerr
#include <sstream>          // std::ostringstream, std::istringstream
#include <iomanip>          // std::setfill, std::setw
#include <ctime>            // std::time, std::localtime
#include <map>              // std::map

// ============================================================================
// MAIN ENTRY POINT
// ============================================================================

/**
 * Main function to handle POST HTTP requests
 * Validates permissions and routes to simple or multipart upload handler
 */
Response handlePostRequest(const Client& client, const Server& server) {
    std::string request_path = client.getRequestPath();

    const Location* location = server.matchLocation(request_path);
    if (!location) {
        // std::cout << "[DEBUG] NO LOCATION FOUND for '" << request_path << "'" << std::endl;
        return Response::createErrorResponse(404, "No matching location found");
    }
    
    if (!location->isMethodAllowed("POST")) {
        return Response::createErrorResponse(405, "Method Not Allowed");
    }
    
    if (!location->isUploadEnabled()) {
        return Response::createErrorResponse(403, "Upload not enabled for this location");
    }

    std::string body = client.getBody();
    if (body.empty()) {
        return Response::createErrorResponse(400, "Bad Request: No data received");
    }
    
    // Check maximum body size
    size_t maxSize = location->getClientMaxBodySize();
    if (maxSize != LOCATION_MAX_BODY_SIZE_UNSET && body.size() > maxSize) {
        return Response::createErrorResponse(413, "Payload Too Large");
    }
    
    std::string contentType = client.getContentType();
    

	std::cout << "📤 POST: Upload request (" << body.size() << " bytes)" << std::endl;
	// std::cout << "[DEBUG] POST upload: " << body.size() << " bytes → " << location->getPath() << std::endl;
    
    if (contentType.find("multipart/form-data") != std::string::npos) {
        return handleMultipartUpload(location, body, contentType);
    } else {
        return handleSimpleUpload(location, body, contentType);
    }
}

// ============================================================================
// UPLOAD HANDLERS
// ============================================================================

/**
 * Handle simple uploads (single file, non-multipart)
 * Generates unique filename and saves raw body content
 */
Response handleSimpleUpload(const Location* location, const std::string& body, const std::string& contentType) {
    
    std::string uploadStore = location->getUploadStore();
    std::string filename = generateUniqueFilename(contentType);
    std::string fullPath = uploadStore + "/" + filename;
    
    if (saveFile(fullPath, body)) {
		std::cout << "[DEBUG]: simple upload - code 201" << std::endl;
        Response response(201);
        response.addDefaultHeaders();
        response.addHeader("Location", "/uploads/" + filename);
        response.setBody("File uploaded successfully: " + filename, "text/plain");
        return response;
    } else {
        return Response::createErrorResponse(500, "Failed to save file");
    }
}

/**
 * Handle multipart form uploads (multiple files + form data)
 * Parses multipart boundaries and processes each part separately
 */
Response handleMultipartUpload(const Location* location, const std::string& body, const std::string& contentType) {

    
    std::string uploadStore = location->getUploadStore();
    std::vector<std::string> savedFiles;
    std::vector<std::pair<std::string, std::string> > formFields;

    std::string boundary = "";
    size_t pos = contentType.find("boundary=");
    if (pos != std::string::npos) {
        boundary = contentType.substr(pos + 9);
        if (boundary.size() >= 2 && boundary[0] == '"' && boundary[boundary.size() - 1] == '"') {
            boundary = boundary.substr(1, boundary.size() - 2);
        }
    }
    
    if (boundary.empty()) {
        return Response::createErrorResponse(400, "Missing boundary in multipart");
    }

    std::string delimiter = "--" + boundary;
    size_t delimiter_len = delimiter.length();
    
    pos = body.find(delimiter);
    if (pos == std::string::npos) {
        return Response::createErrorResponse(400, "No delimiter found in multipart body");
    }
    pos += delimiter_len;

    while (true) {
        // Skip CRLF after delimiter
        while (pos < body.length() && (body[pos] == '\r' || body[pos] == '\n')) {
            pos++;
        }
        size_t next_delimiter = body.find(delimiter, pos);
        if (next_delimiter == std::string::npos) {
            break;
        }
        
        std::string part_data = body.substr(pos, next_delimiter - pos);

        MultipartPart part = parseMultipartPart(part_data);

        if (part.key.empty()) {
   			// std::cout << "[DEBUG] Ignoring multipart section without name (like NGINX)" << std::endl;
			pos = next_delimiter + delimiter_len;
    		continue;
		}
		if (part.isFile) {
			std::string filename = part.filename.empty() ? "unnamed_file" : part.filename;
			std::string safeFilename = generateSafeFilename(uploadStore, filename);
			std::string fullPath = uploadStore + "/" + safeFilename;
			
			if (saveFile(fullPath, part.data)) {
				savedFiles.push_back(safeFilename);
				// std::cout << "[DEBUG] File saved as: " << safeFilename << std::endl;
			}
		} else if (!part.key.empty()) {
			// C'est un champ de formulaire avec nom
			formFields.push_back(std::make_pair(part.key, part.data));
			// std::cout << "[DEBUG] Form field: " << part.key << " = " << part.data << std::endl;
		}
        
        pos = next_delimiter + delimiter_len;
        
        if (pos < body.length() && body.substr(pos, 2) == "--") {
            break;
        }
    }

    Response response(201);
    response.addDefaultHeaders();
    
    std::ostringstream message;
    message << "=== MULTIPART UPLOAD COMPLETED ===\n\n";
    
    if (!savedFiles.empty()) {
        message << "Files uploaded (" << savedFiles.size() << "):\n";
        for (size_t i = 0; i < savedFiles.size(); ++i) {
            message << "  - " << savedFiles[i] << "\n";
        }
        message << "\n";
    }
    
    if (!formFields.empty()) {
        message << "Form data received:\n";
        for (size_t i = 0; i < formFields.size(); ++i) {
            message << "  - " << formFields[i].first << ": " << formFields[i].second << "\n";
        }
    }
    
	std::cout << "✅ Upload completed: " << savedFiles.size() << " file(s), " << formFields.size() << " field(s)" << std::endl;

    response.setBody(message.str(), "text/plain");
    return response;
}

// ============================================================================
// MULTIPART PARSING FUNCTIONS
// ============================================================================

/**
 * Parse individual multipart section
 * Separates headers from data and populates MultipartPart structure
 */
MultipartPart parseMultipartPart(const std::string& part_data) {
    MultipartPart part;
    
    size_t separator = part_data.find("\r\n\r\n");
    if (separator == std::string::npos) {
        // std::cout << "[DEBUG] No header separator found in part" << std::endl;
        return part;
    }
    
    std::string headers = part_data.substr(0, separator);
    std::string data = part_data.substr(separator + 4);
    
    while (!data.empty() && (data[data.length()-1] == '\r' || data[data.length()-1] == '\n')) {
        data.erase(data.length()-1);
    }
    
    parsePartHeaders(headers, part);
    part.data = data;
    
    return part;
}

/**
 * Parse multipart headers (Content-Disposition, Content-Type)
 * Extracts metadata needed to process the multipart section
 */
void parsePartHeaders(const std::string& headers, MultipartPart& part) {
    std::istringstream stream(headers);
    std::string line;
    
    while (std::getline(stream, line)) {
        // Remove trailing \r if present
        if (!line.empty() && line[line.length()-1] == '\r') {
            line.erase(line.length()-1);
        }
        
        if (line.find("Content-Disposition:") == 0) {
            parseContentDisposition(line, part);
        } else if (line.find("Content-Type:") == 0) {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                part.contentType = trim(line.substr(colon + 1));
            }
        }
    }
}

/**
 * Parse Content-Disposition header for form field names and filenames
 * Handles: Content-Disposition: form-data; name="field"; filename="file.jpg"
 */
void parseContentDisposition(const std::string& line, MultipartPart& part) {
    // std::cout << "[DEBUG] === PARSING CONTENT-DISPOSITION ===" << std::endl;
    // std::cout << "[DEBUG] Full line: '" << line << "'" << std::endl;
    
    part.key = "";
    part.filename = "";
    part.isFile = false;
    
    size_t name_start = line.find("name=\"");
    if (name_start != std::string::npos) {
        if (name_start == 0 || line[name_start-1] == ' ' || line[name_start-1] == ';') {
            name_start += 6; // Skip 'name="'
            size_t name_end = line.find("\"", name_start);
            if (name_end != std::string::npos && name_end > name_start) {
                part.key = line.substr(name_start, name_end - name_start);
                // std::cout << "[DEBUG] Found name: '" << part.key << "'" << std::endl;
            }
        }
    }
    
    size_t filename_start = line.find("filename=\"");
    if (filename_start != std::string::npos) {
        if (filename_start == 0 || line[filename_start-1] == ' ' || line[filename_start-1] == ';') {
            filename_start += 10; // Skip 'filename="'
            size_t filename_end = line.find("\"", filename_start);
            if (filename_end != std::string::npos && filename_end > filename_start) {
                part.filename = line.substr(filename_start, filename_end - filename_start);
                part.isFile = true;
                // std::cout << "[DEBUG] Found filename: '" << part.filename << "'" << std::endl;
            }
        }
    }
    
    // std::cout << "[DEBUG] === FINAL RESULT ===" << std::endl;
    // std::cout << "[DEBUG] key: '" << part.key << "'" << std::endl;
    // std::cout << "[DEBUG] filename: '" << part.filename << "'" << std::endl;
    // std::cout << "[DEBUG] isFile: " << (part.isFile ? "YES" : "NO") << std::endl;
    // std::cout << "[DEBUG] ===========================" << std::endl;
}

// ============================================================================
// FILE OPERATIONS
// ============================================================================

/**
 * Save content to file with error handling
 * Creates file in binary mode and verifies successful write
 */
bool saveFile(const std::string& path, const std::string& content) {
    std::ofstream file(path.c_str(), std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Cannot create file: " << path << std::endl;
        return false;
    }
    
    file.write(content.c_str(), content.size());
    file.close();
    
    if (file.fail()) {
        std::cerr << "[ERROR] Failed to write to file: " << path << std::endl;
        return false;
    }
    
    std::cout << "💾 File saved: " << path << std::endl;
    return true;
}

/**
 * Generate safe filename avoiding collisions
 * Adds (1), (2), etc. suffix if original filename already exists
 */
std::string generateSafeFilename(const std::string& uploadPath, const std::string& originalFilename) {
    if (originalFilename.empty()) {
        return generateUniqueFilename("application/octet-stream");
    }
    
    std::string testPath = uploadPath;
    if (testPath[testPath.length()-1] != '/') {
        testPath += "/";
    }
    testPath += originalFilename;
    
    if (!fileExists(testPath)) {
        return originalFilename;
    }
    
    std::string baseName = extractBaseName(originalFilename);
    std::string extension = extractFileExtension(originalFilename);

    for (int counter = 1; counter < 1000; ++counter) {
        std::ostringstream newName;
        newName << baseName << "(" << counter << ")" << extension;
        
        std::string newTestPath = uploadPath;
        if (newTestPath[newTestPath.length()-1] != '/') {
            newTestPath += "/";
        }
        newTestPath += newName.str();
        
        if (!fileExists(newTestPath)) {
            return newName.str();
        }
    }
    
    return generateUniqueFilename("application/octet-stream");
}

/**
 * Generate unique filename based on timestamp and content type
 * Format: upload_YYYYMMDD_HHMMSS.ext
 */
std::string generateUniqueFilename(const std::string& contentType) {
    std::time_t now = std::time(0);
    struct tm* timeinfo = std::localtime(&now);

    std::string extension = getExtensionFromContentType(contentType);
    std::ostringstream ss;
    ss << "upload_" << (timeinfo->tm_year + 1900)
       << std::setfill('0') << std::setw(2) << (timeinfo->tm_mon + 1)
       << std::setfill('0') << std::setw(2) << timeinfo->tm_mday << "_"
       << std::setfill('0') << std::setw(2) << timeinfo->tm_hour
       << std::setfill('0') << std::setw(2) << timeinfo->tm_min
       << std::setfill('0') << std::setw(2) << timeinfo->tm_sec << extension;
    
    return ss.str();
}

// ============================================================================
// UTILITY FUNCTIONS
// ============================================================================

/**
 * Get file extension from MIME content type
 * Maps common MIME types to appropriate file extensions
 */
std::string getExtensionFromContentType(const std::string& contentType) {
    static std::map<std::string, std::string> extMap = createExtMap();

    if (contentType.empty()) {
        return ".txt";
    }

    std::map<std::string, std::string>::const_iterator it = extMap.find(contentType);
    if (it != extMap.end()) {
        return it->second;
    }

    for (it = extMap.begin(); it != extMap.end(); ++it) {
        if (contentType.find(it->first) == 0) {
            return it->second;
        }
    }

    return ".bin";
}

/**
 * Create mapping table from MIME types to file extensions
 * Static initialization of comprehensive content-type to extension mapping
 */
std::map<std::string, std::string> createExtMap() {
    std::map<std::string, std::string> extMap;

    // Text types
    extMap["text/plain"] = ".txt";
    extMap["text/html"] = ".html";
    extMap["text/css"] = ".css";
    extMap["text/javascript"] = ".js";
    extMap["text/xml"] = ".xml";
    extMap["text/csv"] = ".csv";
    
    // Application types
    extMap["application/json"] = ".json";
    extMap["application/xml"] = ".xml";
    extMap["application/pdf"] = ".pdf";
    extMap["application/zip"] = ".zip";
    extMap["application/x-rar-compressed"] = ".rar";
    extMap["application/x-tar"] = ".tar";
    extMap["application/gzip"] = ".gz";
    extMap["application/x-www-form-urlencoded"] = ".form";
    
    // Image types
    extMap["image/jpeg"] = ".jpg";
    extMap["image/png"] = ".png";
    extMap["image/gif"] = ".gif";
    extMap["image/bmp"] = ".bmp";
    extMap["image/webp"] = ".webp";
    extMap["image/svg+xml"] = ".svg";
    extMap["image/x-icon"] = ".ico";
    extMap["image/tiff"] = ".tiff";
    
    // Audio types
    extMap["audio/mpeg"] = ".mp3";
    extMap["audio/wav"] = ".wav";
    extMap["audio/ogg"] = ".ogg";
    extMap["audio/mp4"] = ".m4a";
    extMap["audio/x-flac"] = ".flac";
    extMap["audio/aac"] = ".aac";
    
    // Video types
    extMap["video/mp4"] = ".mp4";
    extMap["video/avi"] = ".avi";
    extMap["video/quicktime"] = ".mov";
    extMap["video/x-msvideo"] = ".avi";
    extMap["video/webm"] = ".webm";
    extMap["video/x-matroska"] = ".mkv";
    extMap["video/x-flv"] = ".flv";
    
    // Office document types
    extMap["application/msword"] = ".doc";
    extMap["application/vnd.openxmlformats-officedocument.wordprocessingml.document"] = ".docx";
    extMap["application/vnd.ms-excel"] = ".xls";
    extMap["application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"] = ".xlsx";
    extMap["application/vnd.ms-powerpoint"] = ".ppt";
    extMap["application/vnd.openxmlformats-officedocument.presentationml.presentation"] = ".pptx";
    
    // Default types
    extMap["application/octet-stream"] = ".bin";
    extMap["multipart/form-data"] = ".multipart";
    
    return extMap;
}

/**
 * Extract file extension from filename (including dot)
 * Returns empty string if no extension found
 */
std::string extractFileExtension(const std::string& filename) {
    size_t lastDot = filename.find_last_of('.');
    if (lastDot == std::string::npos || lastDot == filename.length() - 1) {
        return "";
    }
    return filename.substr(lastDot);
}

/**
 * Extract base filename without extension
 * Used for generating collision-safe filenames
 */
std::string extractBaseName(const std::string& filename) {
    size_t lastDot = filename.find_last_of('.');
    if (lastDot == std::string::npos) {
        return filename;
    }
    return filename.substr(0, lastDot);
}

/**
 * Get current timestamp as formatted string
 * Format: YYYY-MM-DD_HH-MM-SS for use in filenames
 */
std::string getCurrentTimestamp() {
    std::time_t now = std::time(0);
    struct tm* timeinfo = std::localtime(&now);
    
    std::ostringstream ss;
    ss << (timeinfo->tm_year + 1900) << "-"
       << std::setfill('0') << std::setw(2) << (timeinfo->tm_mon + 1) << "-"
       << std::setfill('0') << std::setw(2) << timeinfo->tm_mday << "_"
       << std::setfill('0') << std::setw(2) << timeinfo->tm_hour << "-"
       << std::setfill('0') << std::setw(2) << timeinfo->tm_min << "-"
       << std::setfill('0') << std::setw(2) << timeinfo->tm_sec;
    
    return ss.str();
}