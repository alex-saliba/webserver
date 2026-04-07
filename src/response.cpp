#include "response.hpp"
#include "utils.hpp"
#include <ctime>


// Constructeurs
Response::Response() : _status_code(200), _status_message("OK") {}

Response::Response(int status_code) : _status_code(status_code) {
    _status_message = getDefaultStatusMessage(status_code);
}

Response::Response(int status_code, const std::string& status_message) 
    : _status_code(status_code), _status_message(status_message) {}

Response::~Response() {}


// Messages de statut par défaut
std::string Response::getDefaultStatusMessage(int code) const {
    switch (code) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Payload Too Large";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 503: return "Service Unavailable";
        default: return "Unknown Status";
    }
}

// Setters
void Response::setStatus(int code) {
    _status_code = code;
    _status_message = getDefaultStatusMessage(code);
}

void Response::setStatus(int code, const std::string& message) {
    _status_code = code;
    _status_message = message;
}

void Response::addHeader(const std::string& key, const std::string& value) {
    _headers[key] = value;
}

void Response::setBody(const std::string& body) {
    _body = body;
    // Mettre à jour automatiquement Content-Length
    addHeader("Content-Length", intToString(body.length()));
}

void Response::setBody(const std::string& body, const std::string& content_type) {
    _body = body;
    addHeader("Content-Type", content_type);
    addHeader("Content-Length", intToString(body.length()));
}

// Getters
int Response::getStatusCode() const { return _status_code; }
const std::string& Response::getStatusMessage() const { return _status_message; }
const std::string& Response::getBody() const { return _body; }
const std::map<std::string, std::string>& Response::getHeaders() const { return _headers; }

// Ajouter des headers par défaut
void Response::addDefaultHeaders() {
    // Date actuelle
    time_t now = time(0);
    char* dt = ctime(&now);
    std::string date_str(dt);
    // Supprimer le \n à la fin
    if (!date_str.empty() && date_str[date_str.length()-1] == '\n') {
        date_str.erase(date_str.length()-1);
    }
    addHeader("Date", date_str);
    
    // Serveur
    addHeader("Server", "webserv/1.0");
    
    // Connection
    addHeader("Connection", "close");
}

// Fonction principale : génère la réponse HTTP complète
std::string Response::toString() const {
    std::ostringstream response;
    
    // Status line : HTTP/1.1 200 OK
    response << "HTTP/1.1 " << _status_code << " " << _status_message << "\r\n";
    
    // Headers
    for (std::map<std::string, std::string>::const_iterator it = _headers.begin(); 
         it != _headers.end(); ++it) {
        response << it->first << ": " << it->second << "\r\n";
    }
    
    // Ligne vide pour séparer headers et body
    response << "\r\n";
    
    // Body
    response << _body;
    
    return response.str();
}

// Fonctions utilitaires statiques
Response Response::createOkResponse(const std::string& body, const std::string& content_type) {
    Response response(200);
    response.addDefaultHeaders();
    response.setBody(body, content_type);
    return response;
}

Response Response::createErrorResponse(int code, const std::string& message) {
    Response response(code);
    response.addDefaultHeaders();
    
    std::string error_message = message.empty() ? response.getDefaultStatusMessage(code) : message;
    
    // Créer une page HTML d'erreur simple
    std::ostringstream html;
    html << "<!DOCTYPE html>\n"
         << "<html>\n"
         << "<head><title>" << code << " " << error_message << "</title></head>\n"
         << "<body>\n"
         << "<h1>" << code << " " << error_message << "</h1>\n"
         << "<hr>\n"
         << "<p>webserv/1.0</p>\n"
         << "</body>\n"
         << "</html>";
    
    response.setBody(html.str(), "text/html");
    return response;
}

Response Response::createRedirectResponse(int code, const std::string& location) {
    Response response(code);
    response.addDefaultHeaders();
    response.addHeader("Location", location);
    
    // Body optionnel pour les redirections
    std::ostringstream html;
    html << "<!DOCTYPE html>\n"
         << "<html>\n"
         << "<head><title>Redirecting...</title></head>\n"
         << "<body>\n"
         << "<h1>Redirecting...</h1>\n"
         << "<p>You are being redirected to <a href=\"" << location << "\">" << location << "</a></p>\n"
         << "</body>\n"
         << "</html>";
    
    response.setBody(html.str(), "text/html");
    return response;
}