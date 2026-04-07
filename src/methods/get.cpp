#include "methods/get.hpp"
#include <fstream> // std::ifstream
#include <sstream> // std::ostringstream
#include <iostream>
#include <sys/stat.h> // struct stat, stat(), ...
#include <dirent.h> // DIR*, opendir(), ...
#include <algorithm> // std::transform
#include <unistd.h> // access()

/**
 * Main function to handle GET HTTP requests
 * Validates location, method permissions, and routes to appropriate handler
 */
Response handleGetRequest(const Client& client, const Server& server) {
    std::string request_path = client.getRequestPath();

    const Location* location = server.matchLocation(request_path);
    if (!location) {
        // std::cout << "[DEBUG] NO LOCATION FOUND for '" << request_path << "'" << std::endl;
        return Response::createErrorResponse(404, "No matching location found");
    }
    
    if (!location->isMethodAllowed("GET")) {
        return Response::createErrorResponse(405, "Method Not Allowed");
    }
    
    if (location->getReturnCode() != 0) {
        return Response::createRedirectResponse(location->getReturnCode(), location->getReturnUrl());
    }
    
    std::string root = location->getRoot();
    std::string full_path = root + request_path;

    // std::cout << "[DEBUG] GET request: " << request_path << " → " << location->getPath() << std::endl;

    if (full_path.find("..") != std::string::npos) {
        return Response::createErrorResponse(403, "Access denied");
    }
    
    struct stat path_stat;
    if (stat(full_path.c_str(), &path_stat) != 0) {
        return Response::createErrorResponse(404, "File not found");
    }
    
    if (S_ISDIR(path_stat.st_mode)) {
		std::cout << "📁 GET: Serving directory " << request_path << std::endl;
        return serveDirectory(full_path, request_path, location->getAutoindex());
    } else if (S_ISREG(path_stat.st_mode)) {
		std::cout << "📄 GET: Serving file " << request_path << std::endl;
        return serveFile(full_path);
    } else {
        return Response::createErrorResponse(403, "Forbidden");
    }
}

/**
 * Determine MIME content type based on file extension
 * Maps common file extensions to their Content-Type headers
 */
// std::string getContentType(const std::string& filename) {
//     size_t dot_pos = filename.find_last_of('.');
//     if (dot_pos == std::string::npos) {
//         return "application/octet-stream";
//     }
    
//     std::string extension = filename.substr(dot_pos);
//     std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);
    
//     if (extension == ".html" || extension == ".htm") return "text/html";
//     if (extension == ".css") return "text/css";
//     if (extension == ".js") return "application/javascript";
//     if (extension == ".json") return "application/json";
//     if (extension == ".xml") return "application/xml";
//     if (extension == ".txt") return "text/plain";
//     if (extension == ".jpg" || extension == ".jpeg") return "image/jpeg";
//     if (extension == ".png") return "image/png";
//     if (extension == ".gif") return "image/gif";
//     if (extension == ".svg") return "image/svg+xml";
//     if (extension == ".ico") return "image/x-icon";
//     if (extension == ".pdf") return "application/pdf";
//     if (extension == ".zip") return "application/zip";
    
//     return "application/octet-stream";
// }

std::string getContentType(const std::string& filename) {
    size_t dot_pos = filename.find_last_of('.');
    
    // If there's no dot, or the dot is the last character, we can't determine the type.
    if (dot_pos == std::string::npos || dot_pos == filename.length() - 1) {
        return "application/octet-stream";
    }
    
    std::string extension = filename.substr(dot_pos);
    
    // --- START OF FIX ---
    // Sanitize the extension string by keeping only alphanumeric chars and the dot.
    // This removes trailing characters like quotes.
    std::string sanitized_extension;
    for (size_t i = 0; i < extension.length(); ++i) {
        if (std::isalnum(extension[i]) || extension[i] == '.') {
            sanitized_extension += extension[i];
        }
    }
    // --- END OF FIX ---

    // Now, use the sanitized extension for comparison.
    std::transform(sanitized_extension.begin(), sanitized_extension.end(), sanitized_extension.begin(), ::tolower);
    
    if (sanitized_extension == ".html" || sanitized_extension == ".htm") return "text/html";
    if (sanitized_extension == ".css") return "text/css";
    if (sanitized_extension == ".js") return "application/javascript";
    if (sanitized_extension == ".json") return "application/json";
    if (sanitized_extension == ".xml") return "application/xml";
    if (sanitized_extension == ".txt") return "text/plain"; // This will now match!
    if (sanitized_extension == ".jpg" || sanitized_extension == ".jpeg") return "image/jpeg";
    if (sanitized_extension == ".png") return "image/png";
    if (sanitized_extension == ".gif") return "image/gif";
    if (sanitized_extension == ".svg") return "image/svg+xml";
    if (sanitized_extension == ".ico") return "image/x-icon";
    if (sanitized_extension == ".pdf") return "application/pdf";
    if (sanitized_extension == ".zip") return "application/zip";
    
    return "application/octet-stream";
}

/**
 * Read entire file content into string
 * Opens file in binary mode for proper handling of all file types
 */
std::string readFile(const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    std::ostringstream content;
    content << file.rdbuf();
	
    return content.str();
}

/**
 * Serve a single file with appropriate headers
 * Reads file content and sets proper Content-Type
 */
Response serveFile(const std::string& file_path) {
    if (!fileExists(file_path)) {
        return Response::createErrorResponse(404, "File not found");
    }
    
	if (access(file_path.c_str(), R_OK) != 0) {
        return Response::createErrorResponse(403, "Cannot read file");
    }

    std::string content = readFile(file_path);
    std::string content_type = getContentType(file_path);
    
    Response response(200);
    response.addDefaultHeaders();
    response.setBody(content, content_type);
    
	std::cout << "✅ File served: " << file_path << " (" << content.size() << " bytes)" << std::endl;

    return response;
}

/**
 * Find first existing index file in directory
 * Checks common index filenames in order of preference
 */
std::string findIndexFile(const std::string& dir_path, const std::vector<std::string>& index_files) {
    for (std::vector<std::string>::const_iterator it = index_files.begin(); it != index_files.end(); ++it) {
        std::string index_path = dir_path;
        if (index_path[index_path.length()-1] != '/') {
            index_path += "/";
        }
        index_path += *it;
        
        if (fileExists(index_path)) {
            return index_path;
        }
    }
    return "";
}

/**
 * Serve directory content (index file or listing)
 * First tries to serve index files, then generates directory listing if enabled
 */
Response serveDirectory(const std::string& dir_path, const std::string& request_path, bool autoindex) {
    std::vector<std::string> default_index_files;
    default_index_files.push_back("index.html");
    default_index_files.push_back("index.htm");
    default_index_files.push_back("default.html");
    
    std::string index_file = findIndexFile(dir_path, default_index_files);
    if (!index_file.empty()) {
        return serveFile(index_file);
    }
    
    if (autoindex) {
        return generateDirectoryListing(dir_path, request_path);
    } else {
        return Response::createErrorResponse(403, "Directory listing disabled");
    }
}

/**
 * Generate HTML directory listing page
 * Creates browsable file/folder list with parent navigation
 */
// Response generateDirectoryListing(const std::string& dir_path, const std::string& request_path) {
//     DIR* dir = opendir(dir_path.c_str());
//     if (!dir) {
//         return Response::createErrorResponse(403, "Cannot access directory");
//     }
    
//     std::ostringstream html;
//     html << "<!DOCTYPE html>\n"
//          << "<html>\n"
//          << "<head>\n"
//          << "<title>Directory listing for " << request_path << "</title>\n"
//          << "<style>\n"
//          << "body { font-family: Arial, sans-serif; margin: 40px; }\n"
//          << "h1 { color: #333; }\n"
//          << "a { text-decoration: none; color: #0066cc; }\n"
//          << "a:hover { text-decoration: underline; }\n"
//          << "ul { list-style-type: none; padding: 0; }\n"
//          << "li { margin: 5px 0; }\n"
//          << "</style>\n"
//          << "</head>\n"
//          << "<body>\n"
//          << "<h1>Directory listing for " << request_path << "</h1>\n"
//          << "<ul>\n";
    
//     // Add parent directory link if not at root
//     if (request_path != "/") {
//         std::string parent_path = request_path;
//         if (parent_path[parent_path.length()-1] == '/') {
//             parent_path = parent_path.substr(0, parent_path.length()-1);
//         }
//         size_t last_slash = parent_path.find_last_of('/');
//         if (last_slash != std::string::npos) {
//             parent_path = parent_path.substr(0, last_slash + 1);
//         } else {
//             parent_path = "/";
//         }
//         html << "<li><a href=\"" << parent_path << "\">../</a></li>\n";
//     }
    
//     struct dirent* entry;
//     while ((entry = readdir(dir)) != NULL) {
//         std::string filename = entry->d_name;
        
//         if (filename == "." || filename == "..") {
//             continue;
//         }
        
//         std::string full_file_path = dir_path;
//         if (full_file_path[full_file_path.length()-1] != '/') {
//             full_file_path += "/";
//         }
//         full_file_path += filename;
        
//         struct stat file_stat;
//         if (stat(full_file_path.c_str(), &file_stat) == 0) {
//             std::string link_path = request_path;
//             if (link_path[link_path.length()-1] != '/') {
//                 link_path += "/";
//             }
//             link_path += filename;
            
//             if (S_ISDIR(file_stat.st_mode)) {
//                 html << "<li><a href=\"" << link_path << "/\">" << filename << "/</a></li>\n";
//             } else {
//                 html << "<li><a href=\"" << link_path << "\">" << filename << "</a></li>\n";
//             }
//         }
//     }
    
//     html << "</ul>\n"
//          << "<hr>\n"
//          << "<p><em>webserv/1.0</em></p>\n"
//          << "</body>\n"
//          << "</html>";
    
//     closedir(dir);
    
// 	std::cout << "✅ Directory listing generated for: " << request_path << std::endl;
	
//     Response response(200);
//     response.addDefaultHeaders();
//     response.setBody(html.str(), "text/html");
    
//     return response;
// }

#include <ctime>

//Reworked the function:
// added timestamp and size
//reworked display in a table
//added crossscripting protection

// File entry structure
struct FileEntry {
    std::string name;
    std::string full_path;
    bool is_dir;
    time_t last_modified;
    off_t size;
};

// Sort case-insensitive by name
bool compareFileEntries(const FileEntry& a, const FileEntry& b) {
    return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
}

// Format file size (e.g. 1.2 MB)
std::string formatSize(off_t size) {
    std::ostringstream out;
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double readable = static_cast<double>(size);
    int unit_index = 0;
    while (readable >= 1024.0 && unit_index < 4) {
        readable /= 1024.0;
        unit_index++;
    }
    out.setf(std::ios::fixed);
    out.precision(1);
    out << readable << " " << units[unit_index];
    return out.str();
}

// Escape &, <, >, ", ' to prevent XSS
std::string htmlEscape(const std::string& input) {
    std::ostringstream escaped;
    for (size_t i = 0; i < input.length(); ++i) {
        char c = input[i];
        switch (c) {
            case '&':  escaped << "&amp;"; break;
            case '<':  escaped << "&lt;"; break;
            case '>':  escaped << "&gt;"; break;
            case '"':  escaped << "&quot;"; break;
            case '\'': escaped << "&#39;"; break;
            default:   escaped << c; break;
        }
    }
    return escaped.str();
}

Response generateDirectoryListing(const std::string& dir_path, const std::string& request_path) {
    DIR* dir = opendir(dir_path.c_str());
    if (!dir) {
        return Response::createErrorResponse(403, "Cannot access directory");
    }

    std::vector<FileEntry> entries;
    struct dirent* entry;

    while ((entry = readdir(dir)) != NULL) {
        std::string filename = entry->d_name;
        if (filename == "." || filename == "..")
            continue;

        std::string full_file_path = dir_path;
        if (!full_file_path.empty() && full_file_path[full_file_path.size() - 1] != '/')
            full_file_path += "/";
        full_file_path += filename;

        struct stat file_stat;
        if (lstat(full_file_path.c_str(), &file_stat) != 0)
            continue;

        if (S_ISLNK(file_stat.st_mode) || access(full_file_path.c_str(), R_OK) != 0)
            continue;

        FileEntry f;
        f.name = filename;
        f.full_path = full_file_path;
        f.is_dir = S_ISDIR(file_stat.st_mode);
        f.last_modified = file_stat.st_mtime;
        f.size = file_stat.st_size;
        entries.push_back(f);
    }

    closedir(dir);
    std::sort(entries.begin(), entries.end(), compareFileEntries);

    std::ostringstream html;
    html << "<!DOCTYPE html>\n"
         << "<html>\n"
         << "<head>\n"
         << "<title>Directory listing for " << htmlEscape(request_path) << "</title>\n"
         << "<style>\n"
         << "body { font-family: Arial, sans-serif; margin: 40px; }\n"
         << "h1 { color: #333; }\n"
         << "a { text-decoration: none; color: #0066cc; }\n"
         << "a:hover { text-decoration: underline; }\n"
         << "table { width: 100%; border-collapse: collapse; }\n"
         << "th, td { text-align: left; padding: 8px; border-bottom: 1px solid #ddd; }\n"
         << "</style>\n"
         << "</head>\n"
         << "<body>\n"
         << "<h1>Directory listing for " << htmlEscape(request_path) << "</h1>\n"
         << "<table>\n"
         << "<tr><th>Name</th><th>Last Modified</th><th>Size</th></tr>\n";

    // Parent link
    if (request_path != "/") {
        std::string parent_path = request_path;
        if (!parent_path.empty() && parent_path[parent_path.size() - 1] == '/')
            parent_path.erase(parent_path.size() - 1);
        size_t last_slash = parent_path.find_last_of('/');
        parent_path = (last_slash != std::string::npos) ? parent_path.substr(0, last_slash + 1) : "/";
        html << "<tr><td><a href=\"" << htmlEscape(parent_path) << "\">../</a></td><td></td><td></td></tr>\n";
    }

    // Files and folders
    for (std::vector<FileEntry>::const_iterator it = entries.begin(); it != entries.end(); ++it) {
        std::string link_path = request_path;
        if (!link_path.empty() && link_path[link_path.size() - 1] != '/')
            link_path += "/";
        link_path += it->name;

        char time_buf[64];
        std::tm* tm_info = std::localtime(&it->last_modified);
        if (tm_info)
            strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", tm_info);
        else
            strcpy(time_buf, "Unknown");

        std::string size_str = it->is_dir ? "-" : formatSize(it->size);

        html << "<tr><td><a href=\"" << htmlEscape(link_path);
        if (it->is_dir)
            html << "/\">" << htmlEscape(it->name) << "/</a></td>";
        else
            html << "\">" << htmlEscape(it->name) << "</a></td>";

        html << "<td>" << time_buf << "</td>"
             << "<td>" << size_str << "</td></tr>\n";
    }

    html << "</table>\n"
         << "<hr>\n"
         << "<p><em>webserv/1.0</em></p>\n"
         << "</body>\n"
         << "</html>";

    std::cout << "✅ Directory listing generated for: " << request_path << std::endl;

    Response response(200);
    response.addDefaultHeaders();
    response.setBody(html.str(), "text/html");

    return response;
}
