#include "methods/delete.hpp"
#include "methods/post.hpp" //fileExists()
#include <iostream>         // std::cout, std::cerr
#include <unistd.h>         // unlink, access
#include <sys/stat.h>       // stat, S_ISREG
#include <cstring>          // strerror
#include <cerrno>           // errno

// ============================================================================
// MAIN ENTRY POINT
// ============================================================================

/**
 * Main function to handle DELETE HTTP requests
 * Validates permissions and deletes requested file from server
 */
Response handleDeleteRequest(const Client& client, const Server& server) {
    std::string request_path = client.getRequestPath();
    std::cout << "🗑️  DELETE: Removing " << request_path << std::endl;
    
    const Location* location = server.matchLocation(request_path);
    if (!location) {
        return Response::createErrorResponse(404, "No matching location found");
    }
    
    if (!location->isMethodAllowed("DELETE")) {
        return Response::createErrorResponse(405, "Method Not Allowed");
    }
    
    std::string root = location->getRoot();
    std::string full_path = root + request_path;

    if (!isPathSafe(full_path, root)) {
        return Response::createErrorResponse(403, "Access denied");
    }

    struct stat file_stat;
    if (stat(full_path.c_str(), &file_stat) != 0) {
        // Le fichier n'existe pas
        return Response::createErrorResponse(404, "File not found");
    }
    
    // 6. Vérifier que c'est un fichier régulier (pas un dossier)
    if (!S_ISREG(file_stat.st_mode)) {
        if (S_ISDIR(file_stat.st_mode)) {
            // C'est un répertoire - NGINX retourne 403 pour DELETE sur un répertoire
            return Response::createErrorResponse(403, "Cannot delete directory");
        } else {
            // Autre type de fichier (symlink, device, etc.)
            return Response::createErrorResponse(403, "Cannot delete this type of resource");
        }
    }
    
    // 7. Vérifier les permissions d'écriture
    if (access(full_path.c_str(), W_OK) != 0) {
        // Pas de permission d'écriture
        return Response::createErrorResponse(403, "Permission denied");
    }
    
    // 8. Tentative de suppression
    if (deleteFile(full_path)) {
        // Succès - 204 No Content (pas de body)
        Response response(204);
        response.addDefaultHeaders();
        return response;
    } else {
        // Échec de la suppression (erreur système)
        return Response::createErrorResponse(500, "Failed to delete file");
    }
}

// ============================================================================
// SECURITY FUNCTIONS
// ============================================================================

/**
 * Validate file path for security (prevent path traversal attacks)
 * Checks for ../ sequences and ensures path stays within root
 */
bool isPathSafe(const std::string& full_path, const std::string& root) {
    // Prevent path traversal attacks (../../../etc/passwd)
    if (full_path.find("..") != std::string::npos) {
        return false;
    }
    
    // Ensure path is within server root directory
    if (full_path.find(root) != 0) {
        return false;
    }
    
    return true;
}

// ============================================================================
// FILE OPERATIONS
// ============================================================================

/**
 * Safely delete file from filesystem
 * Checks permissions, and handles errors
 */
bool deleteFile(const std::string& path) {
    // Check write permissions before attempting deletion
    if (access(path.c_str(), W_OK) != 0) {
        std::cerr << "[ERROR] No write permission for: " << path << " - " << strerror(errno) << std::endl;
        return false;
    }
    
    // Attempt to delete the file
    if (unlink(path.c_str()) == 0) {
        std::cout << "✅ File deleted: " << path << std::endl;
        return true;
    } else {
        std::cerr << "[ERROR] Cannot delete file: " << path << " - " << strerror(errno) << std::endl;
        return false;
    }
}