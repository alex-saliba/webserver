#ifndef RESPONSE_HPP
# define RESPONSE_HPP

#include <string>
#include <map>
#include <sstream>

class Response {
private:
    int _status_code;
    std::string _status_message;
    std::map<std::string, std::string> _headers;
    std::string _body;
    
    // Fonction pour obtenir le message de statut par défaut
    std::string getDefaultStatusMessage(int code) const;

public:
    // Constructeurs
    Response();
    Response(int status_code);
    Response(int status_code, const std::string& status_message);
    ~Response();

    // Setters
    void setStatus(int code);
    void setStatus(int code, const std::string& message);
    void addHeader(const std::string& key, const std::string& value);
    void setBody(const std::string& body);
    void setBody(const std::string& body, const std::string& content_type);

    // Getters
    int getStatusCode() const;
    const std::string& getStatusMessage() const;
    const std::string& getBody() const;
    const std::map<std::string, std::string>& getHeaders() const;

    // Fonction principale : génère la réponse HTTP complète
    std::string toString() const;

    // Fonctions utilitaires statiques pour créer des réponses communes
    static Response createOkResponse(const std::string& body, const std::string& content_type = "text/html");
    static Response createErrorResponse(int code, const std::string& message = "");
    static Response createRedirectResponse(int code, const std::string& location);

    // Fonction pour ajouter des headers par défaut
    void addDefaultHeaders();
};

#endif