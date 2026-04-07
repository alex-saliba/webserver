#include "location.hpp"
#include "utils.hpp"
#include <stdexcept>   // For std::invalid_argument
#include <algorithm>   // For std::transform, std::find_if
#include <cctype>      // For ::toupper
#include <set>         // For valid methods/codes sets
#include <iostream>    // For potential debug/warning output (optional)
#include <sstream>     // For string conversions if needed


//on cree un namespace pour avoir des fonctions qu'on ne peut utiliser que dans ce fichier
namespace { //mon pemier namespace ever, pas sur qu'on l'utilise comme ça
    //quelles sont les methodes qu'on va accepter?
    std::set<std::string> createValidHttpMethods() {
        std::set<std::string> methods;
        methods.insert("GET");
        methods.insert("POST");
        methods.insert("DELETE");
        return methods;
    }
    const std::set<std::string> VALID_HTTP_METHODS = createValidHttpMethods();

    //quels sont les codes de redirection qu'on va accepter
    std::set<int> createValidRedirectCodes() {
        std::set<int> codes;
        codes.insert(301);
        codes.insert(302);
        codes.insert(307);
        codes.insert(308);
        return codes;
    }
    const std::set<int> VALID_REDIRECT_CODES = createValidRedirectCodes();

}


// fonction pour check si la methode est acceptée ou pas
bool Location::isValidHttpMethod(const std::string& method) {
    return VALID_HTTP_METHODS.count(method);
}
//fonction pour check si le code de redirection est acceptable
bool Location::isValidRedirectCode(int code) {
    return VALID_REDIRECT_CODES.count(code);
}

// Constructor et Destructor
Location::Location() :
    _path(""),
    _methods(),
    _root(""),
    _autoindex(false),
    _index_files(),
    // _cgi_extension(""),
    // _cgi_path(""),
	_cgi_configs(),
    _upload_enable(false),
    _upload_store(""),
    _return_code(0),
    _return_url(""),
    _client_max_body_size(LOCATION_MAX_BODY_SIZE_UNSET) // Initialize to sentinel
{}

Location::~Location() {}

// Tous les setters avec leur validation
void Location::setPath(const std::string& path) {
    if (path.empty()) throw std::invalid_argument("Location path cannot be empty.");
    if (path[0] != '/') std::cerr << "Warning: Location path '" << path << "' does not start with '/'. Ensure this is intended." << std::endl;
    _path = path;
}

void Location::addMethod(const std::string& method) {
    std::string upper_method = method;
	// std::cout << "[DEBUG] Adding method: '" << upper_method << "'" << std::endl;
    std::transform(upper_method.begin(), upper_method.end(), upper_method.begin(), (int(*)(int))std::toupper); //si jamais les methodes sont en miniscules ont converti vers majiscule
    if (!isValidHttpMethod(upper_method)) throw std::invalid_argument("Invalid or unsupported HTTP method provided: " + method);
    _methods.insert(upper_method);
}

void Location::setRoot(const std::string& root) {
    if (root.empty()) throw std::invalid_argument("Root path cannot be empty for location '" + _path + "'.");
    _root = root;
    if (_root.length() > 1 && _root[_root.length() - 1] == '/') _root.erase(_root.length() - 1); //check si on a une longueur superieure a 1 et si ça fini par /
}

void Location::setAutoindex(bool autoindex) { _autoindex = autoindex; }

void Location::addIndexFile(const std::string& index_file) {
    if (index_file.empty()) throw std::invalid_argument("Index file name cannot be empty for location '" + _path + "'.");
    _index_files.push_back(index_file);
}

// void Location::setCgiExtension(const std::string& extension) {
//     if (extension.empty()) throw std::invalid_argument("CGI extension cannot be empty for location '" + _path + "'.");
//     if (extension[0] != '.') {
//          _cgi_extension = "." + extension;
//          std::cerr << "Warning: CGI extension '" << extension << "' did not start with '.'. Prepended '.'." << std::endl;
//     } else _cgi_extension = extension;
// }

// void Location::setCgiPath(const std::string& path) {
//     if (path.empty()) throw std::invalid_argument("CGI path cannot be empty when CGI is configured for location '" + _path + "'.");
//     _cgi_path = path;
// }

void Location::setUploadEnable(bool enable) { _upload_enable = enable; }

void Location::setUploadStore(const std::string& store) {
    if (store.empty() && _upload_enable) throw std::invalid_argument("Upload store path cannot be empty when uploads are enabled for location '" + _path + "'.");
    _upload_store = store;
    if (_upload_store.length() > 1 && _upload_store[_upload_store.length() - 1] == '/') _upload_store.erase(_upload_store.length() - 1); //check si on a une longueur superieure a 1 et si ça fini par /
}


void Location::setReturn(int code, const std::string& url) {
    if (code < 100 || code > 599) { // check si on a un code dans les 1xx a 5xx
         throw std::invalid_argument("Invalid HTTP status code (" + intToStringParser(code) + ") specified for return directive in location '" + _path + "'. Must be between 100 and 599.");
    }

    if (isValidRedirectCode(code)) { // check si c'est un code de redirection valable 301, 302, 303, 307, 308 https://storychief.io/blog/301-302-307-308-redirect
        if (url.empty()) {
            // Only throw this error for actual redirect codes that need a target URL
            throw std::invalid_argument("Redirect code (" + intToStringParser(code) + ") specified but return URL is empty for location '" + _path + "'.");
        }
        // Optional: Basic URL validation for redirects can remain
        if (!url.empty() && url[0] != '/' && url.find("://") == std::string::npos) {
             std::cerr << "Warning: Redirect URL '" << url << "' for location '" << _path << "' appears to be relative without starting '/'. Ensure this is intended." << std::endl;
        }
    }

    _return_code = code;
    _return_url = url;
}

void Location::setClientMaxBodySize(size_t size) {
    _client_max_body_size = size;
}

// getters
const std::string& Location::getPath() const { return _path; }
const std::set<std::string>& Location::getMethods() const { return _methods; }
const std::string& Location::getRoot() const { return _root; }
bool Location::getAutoindex() const { return _autoindex; }
const std::vector<std::string>& Location::getIndexFiles() const { return _index_files; }
// const std::string& Location::getCgiExtension() const { return _cgi_extension; }
// const std::string& Location::getCgiPath() const { return _cgi_path; }
bool Location::isUploadEnabled() const { return _upload_enable; }
const std::string& Location::getUploadStore() const { return _upload_store; }
int Location::getReturnCode() const { return _return_code; }
const std::string& Location::getReturnUrl() const { return _return_url; }
size_t Location::getClientMaxBodySize() const { return _client_max_body_size; }

// checker pour les methodes GET, DELETE et POST, si jamais y a rien on va quand même mettre GET comme methode par defaut 🎁🎉Feeling generous today🎁🎉
bool Location::isMethodAllowed(const std::string& method) const {
     if (_methods.empty()) return method == "GET";
    std::string upper_method = method;
    std::transform(upper_method.begin(), upper_method.end(), upper_method.begin(), (int(*)(int))std::toupper); //mettre en majiscule les methodes
	// for (std::set<std::string>::iterator it = _methods.begin(); it != _methods.end(); it++) {
	// 	std::cout << "[DEBUG] Available method: " << *it << std::endl;
	// }
    return _methods.count(upper_method);
}

// Nouvelle méthode pour ajouter un CGI
void Location::addCgiConfig(const std::string& extension, const std::string& interpreter) {
	std::string ext = extension;
    if (ext[0] != '.') {
       ext = "." + ext;  // Ajouter le point si manquant
    }
    _cgi_configs[ext] = interpreter;
}
    
// Vérifier si une extension est supportée
bool Location::hasCgiFor(const std::string& extension) const {
    return _cgi_configs.find(extension) != _cgi_configs.end();
    }
    
    // Obtenir l'interpréteur pour une extension
    std::string Location::getCgiInterpreter(const std::string& extension) const {
        std::map<std::string, std::string>::const_iterator it = _cgi_configs.find(extension);
        if (it != _cgi_configs.end()) {
            return it->second;
        }
        return "";
    }
    
    // Obtenir toutes les extensions CGI supportées
    std::vector<std::string> Location::getSupportedCgiExtensions() const {
        std::vector<std::string> extensions;
        for (std::map<std::string, std::string>::const_iterator it = _cgi_configs.begin(); 
             it != _cgi_configs.end(); ++it) {
            extensions.push_back(it->first);
        }
        return extensions;
    }
    
    // Pour compatibilité avec l'ancien code
    std::string Location::getCgiExtension() const {
        if (!_cgi_configs.empty()) {
            return _cgi_configs.begin()->first;  // Retourne la première extension
        }
        return "";
    }
    
    std::string Location::getCgiPath() const {
        if (!_cgi_configs.empty()) {
            return _cgi_configs.begin()->second;  // Retourne le premier interpréteur
        }
        return "";
    }