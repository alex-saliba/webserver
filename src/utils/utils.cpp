#include "utils.hpp"
#include "webserv.hpp"

std::string urlDecode(const std::string& str) {
    std::ostringstream decoded;
    for (size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '%') {
            if (i + 2 < str.length()) {
                int value;
                std::istringstream hex_stream(str.substr(i + 1, 2));
                if (hex_stream >> std::hex >> value) {
                    decoded << static_cast<char>(value);
                    i += 2;
                } else {
                    decoded << '%'; // Invalid hex, pass as-is
                }
            } else {
                decoded << '%'; // Incomplete escape, pass as-is
            }
        } else if (str[i] == '+') {
            decoded << ' '; // The '+' character is a stand-in for a space
        } else {
            decoded << str[i];
        }
    }
    return decoded.str();
}

std::string toLower(const std::string& input) {
    std::string result = input;
    for (size_t i = 0; i < result.length(); ++i) {
        result[i] = std::tolower(static_cast<unsigned char>(result[i]));
    }
    return (result);
}

std::string trim(const std::string &s) {
    size_t start = s.find_first_not_of(" \t\r\n"); // finds index of first number (because it's not white space).
    size_t end = s.find_last_not_of(" \t\r\n"); // finds index of last number (because it's not white space).
    
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1); // returns the substring without white space if false.
}

std::string intToStringSrv(int value) {
    std::stringstream ss;
    ss << value;
    return ss.str();
}

// Fonction utilitaire pour convertir int en string (C++98)
std::string intToString(int value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

//converter int->string pour nous faciliter la vie pour les cout
std::string intToStringParser(int value) {
	std::stringstream ss;
	ss << value;
	return ss.str();
}


// fonction pour afficher les details d'un serveur specifique, on passe par chaque element possible
// puis on utilise les getters pour afficher les elements
void printServerDetails(const Server& server) {
    std::cout << "\nServer Block Details:" << std::endl;

    const std::set<int>& ports = server.getListenPorts();
    std::cout << "  Listen Ports: ";
    if (ports.empty()) {
        std::cout << "(None defined)";
    } else {
        for (std::set<int>::const_iterator it = ports.begin(); it != ports.end(); ++it) {
            if (it != ports.begin()) std::cout << ", ";
            std::cout << *it;
        }
    }
    std::cout << std::endl;

    const std::vector<std::string>& names = server.getServerNames();
    std::cout << "  Server Name: ";
    if (names.empty()) {
        std::cout << "(None defined)";
    } else {
        for (std::vector<std::string>::const_iterator it = names.begin(); it != names.end(); ++it) {
            if (it != names.begin()) std::cout << ", ";
            std::cout << "'" << *it << "'";
        }
    }
    std::cout << std::endl;

    std::cout << "  Client Max Body Size: " << server.getClientMaxBodySize() << " bytes" << std::endl;

    const std::map<int, std::string>& errors = server.getErrorPages();
    std::cout << "  Error Pages:" << std::endl;
    if (errors.empty()) {
        std::cout << "    (None defined)" << std::endl;
    } else {
        for (std::map<int, std::string>::const_iterator it = errors.begin(); it != errors.end(); ++it) {
            std::cout << "    " << it->first << " -> " << it->second << std::endl;
        }
    }



    const std::vector<Location>& locations = server.getLocations();
    std::cout << "  Locations (" << locations.size() << "):" << std::endl;
    if (locations.empty()) {
        std::cout << "    (None defined!)" << std::endl;
    } else {
        for (std::vector<Location>::const_iterator it = locations.begin(); it != locations.end(); ++it) {
            printLocationDetails(*it);
        }
    }
}
//fonction pour afficher les locations d'un serveur specifique
void printLocationDetails(const Location& location) {
    std::cout << "    Location Path: '" << location.getPath() << "'" << std::endl;

    const std::set<std::string>& methods = location.getMethods();
    std::cout << "      Methods: ";
    if (methods.empty()) {
        std::cout << "(Default: GET, HEAD)";
    } else {
        for (std::set<std::string>::const_iterator it = methods.begin(); it != methods.end(); ++it) {
            if (it != methods.begin()) std::cout << ", ";
            std::cout << *it;
        }
    }
    std::cout << std::endl;

    if (!location.getRoot().empty()) {
        std::cout << "      Root: '" << location.getRoot() << "'" << std::endl;
    }

    std::cout << "      Autoindex: " << (location.getAutoindex() ? "on" : "off") << std::endl;

    const std::vector<std::string>& indexes = location.getIndexFiles();
    if (!indexes.empty()) {
        std::cout << "      Index Files: ";
        for (std::vector<std::string>::const_iterator it = indexes.begin(); it != indexes.end(); ++it) {
            if (it != indexes.begin()) std::cout << ", ";
            std::cout << "'" << *it << "'";
        }
        std::cout << std::endl;
    }

    if (!location.getCgiExtension().empty()) {
        std::cout << "      CGI Pass: extension='" << location.getCgiExtension()
                  << "', path='" << location.getCgiPath() << "'" << std::endl;
    }

    if (location.getClientMaxBodySize() != LOCATION_MAX_BODY_SIZE_UNSET) {
        std::cout << "      Client Max Body Size: " << location.getClientMaxBodySize() << " bytes" << std::endl;
    }

    if (location.isUploadEnabled()) {
        std::cout << "      Upload Enable: on" << std::endl;
        std::cout << "      Upload Store: '" << location.getUploadStore() << "'" << std::endl;
    } else if (!location.getUploadStore().empty()) {
        std::cout << "      Upload Enable: off" << std::endl;
        std::cout << "      Upload Store (set but disabled): '" << location.getUploadStore() << "'" << std::endl;
    }

    if (location.getReturnCode() != 0) {
        std::cout << "      Return: code=" << location.getReturnCode()
                  << ", url='" << location.getReturnUrl() << "'" << std::endl;
    }

    std::cout << "      ---" << std::endl;
}


// Fonction pour lire toute la config du serveur et l'afficher
void displayFullConfig(const ServerConfig& config) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "   Loaded Server Configuration Summary" << std::endl;
    std::cout << "========================================" << std::endl;

    const std::vector<Server>& servers = config.getServers(); //on stock tous les serveurs dans un vector pour iterer dedans

    if (servers.empty()) {
        std::cout << "\nNo server blocks were successfully loaded." << std::endl;
        std::cout << "========================================" << std::endl;
        return;
    }

    std::cout << "\nTotal server blocks loaded: " << servers.size() << std::endl;

    // on loop pour chaque serveur stocké
    for (std::vector<Server>::const_iterator server_it = servers.begin(); server_it != servers.end(); ++server_it) {
        // imprimer avec la fonction juste en haut
        printServerDetails(*server_it);
        std::cout << "----------------------------------------" << std::endl;
    }

    std::cout << "\nEnd of Configuration Summary" << std::endl;
    std::cout << "========================================" << std::endl;
}

bool fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0 && S_ISREG(buffer.st_mode));
}
