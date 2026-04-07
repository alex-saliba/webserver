#include "serverconfig.hpp"
#include <algorithm>
#include <cctype>
#include <vector>
#include <iostream>
#include <cstdlib>

//fonction pour normer le host
std::string ServerConfig::normalizeHost(const std::string& host) {
    std::string normalized = host; //on fait une copie, parceque ça va être modifié et que je veux garder l'original, c'est con j'aurais pu envoyer la variable sans reference...
    size_t colon_pos = normalized.find(':'); //on trouve les : parceque ça separe le port du host, et on sait jamais avec ip v6
    if (colon_pos != std::string::npos) { //si on trouve un : on continue
        size_t first_colon = normalized.find(':'); //on cherche la position du premier :
        size_t last_colon = normalized.rfind(':'); //on cherche la position du dernier :
        bool maybe_ipv6 = (first_colon != last_colon || (!normalized.empty() && normalized[0] == '[')); //on check si c'est le même, si c'est pas le même c'est possible que ça soit une ip v6
        if (!maybe_ipv6 || (normalized[0] == '[' && normalized.find(']') != std::string::npos)) { //on regarde si c'est une ip v6 (en general elels ont des brackets [])
             size_t closing_bracket = normalized.find(']');
             if (normalized[0] != '[' || closing_bracket == std::string::npos || colon_pos > closing_bracket) { //on check si on a un bracket de debut et un de fin qui ait un : aprés
                 normalized = normalized.substr(0, colon_pos); //si oui on on découpe la partie ip v6
             }
        }
    }
    if (normalized.length() >= 2 && normalized[0] == '[' && normalized[normalized.length()-1] == ']') { //au cas ou on check toujours que ça comment par [ et fini par un ]
        normalized = normalized.substr(1, normalized.length() - 2); //on enleve les brackets parcequ'on en a pas besoin: [2001:db8::1] -> 2001:db8::1
    }
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), (int(*)(int))std::tolower); //on sait jamais y a des majiscules ont les mets en miniscule, sinon ça marche pas
    return normalized; //on renvoie un host bien normé que soit ip v4 ou ip v6
}

// Constructor et Destructor
ServerConfig::ServerConfig() : _servers() {}
ServerConfig::~ServerConfig() {}

// le param vraiment minimum pour configurer un serveur est le port, si on a pas bah c'est mort
void ServerConfig::addServer(const Server& server) {
    if (server.getListenPorts().empty()) throw std::invalid_argument("Server block configuration is invalid: must have at least one listen port.");
    _servers.push_back(server);
}

//getter de tous les serveurs stockés dans la config
const std::vector<Server>& ServerConfig::getServers() const { return _servers; }

// matcher pour chopper un serveur en particulier en lui donnant une adresse et un port
const Server* ServerConfig::findServer(const std::string& host, int port) const {
    std::string normalized_host = normalizeHost(host); //on commence par normaliser (fonction tout en haut)
    const Server* default_server = NULL; //on se fait un petit pointeur a renvoyer (la boiboite quoi)
    std::vector<const Server*> port_matches; //on se fait un petit tableau ou on va mettre d'abord tous les servers avec des ports qui matchent
    for (std::vector<Server>::const_iterator it = _servers.begin(); it != _servers.end(); ++it) { //on itere dans les serveurs
        const Server& current_server = *it; //une autre boite pour mettre le server qu'on est en train de check parceque ça me casse les couilles sinon
        const std::set<int>& listen_ports = current_server.getListenPorts(); //choppe moi tous les ports et mets les moi ici parceque ça me casse les couilles aussi
        if (listen_ports.count(port)) { //check si la boiboite contient le bon port qu'on cherche
            port_matches.push_back(&current_server); //on ajoute ce server dans le tableau avec des ports qui matchent
            if (default_server == NULL) default_server = &current_server; //si il n y a pas de serveur part defaut on met le premier qu'on trouve en default pour qu'il ecoute sur toutes les adresses sans port
        }
    }
    if (port_matches.empty()) return NULL; //si y a rien qui colle bah on renvoie rien
    for (std::vector<const Server*>::const_iterator it = port_matches.begin(); it != port_matches.end(); ++it) { //maintenant on itere dans les serveurs dont on a trouvé des ports qui matchent
        const Server* candidate_server = *it; // une boite pour me faciliter la vie toussa toussa
        const std::vector<std::string>& server_names = candidate_server->getServerNames(); //une autre boite ou on met tous les serveurs qu'on va matcher
        if (std::find(server_names.begin(), server_names.end(), normalized_host) != server_names.end()) { //on itere pour troucer le bon serveur avec le bon name
           return candidate_server; //on le retourne une fois trouvé
        }
    }
    return default_server; //si on le trouve pas bah on va retourner le serveur par defaut (soit celui designé comme par  defaut ou alors le premier)
}