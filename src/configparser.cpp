#include "configparser.hpp"
#include "utils.hpp"
#include <limits>
#include <iostream>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <cctype>
#include <vector>
#include <sstream>


//constructor par defaut
ConfigParser::ConfigParser(const std::string& filename) :
	_filename(filename), _lineNumber(0) {}

// le main du perser
void ConfigParser::parse(ServerConfig& config_out) {
	// on vide configStream et on remet le compteur de ligne a zero
	_configStream.str("");
	_configStream.clear();
	_currentToken = "";
	_lineNumber = 0;

	readAndPreprocessFile(); //on charge le fichier de config dans configStream

	// Debug: Print preprocessed stream
	// std::cout << "[DEBUG] === Preprocessed Config Stream START ===\n"
	//	       << "--- (Stream content below) ---\n"
	//           << _configStream.str() // Output the entire stream content
	//           << "\n--- (Stream content above) ---\n"
	//           << "[DEBUG] === Preprocessed Config Stream END ===\n" << std::endl;


	// on commence a iterer chaque token
	while (getNextToken()) {
		if (_currentToken == "server") {
			parseServerBlock(config_out); // si le premier token est server, on est good et on parse
		} else {
			throw syntaxError("Unexpected token '" + _currentToken + "' at top level. Expected 'server'."); //pas de server, pas de chocolat
		}
	}
	if (config_out.getServers().empty()) { //check si on a reussi a lire quoi que ce soit
		std::cerr << "Warning: Configuration file '" << _filename << "' loaded, but no server blocks were defined or successfully parsed." << std::endl;
	}
}

// Gestion du fichier
void ConfigParser::readAndPreprocessFile() {
	std::ifstream file(_filename.c_str()); 
	if (!file.is_open()) { //on tente d'ouvrir le fichier
		throw std::runtime_error("Could not open configuration file: " + _filename);
	}
	_configStream.str(""); _configStream.clear(); //on vide absolument tout dans ConfigStream
	std::string line; size_t currentLineNum = 0; //on Get Next Line?
	while (std::getline(file, line)) {
		currentLineNum++; //on stock ici le numero de ligne qu'on gere parceque c'est cool de pouvoir afficher le numero de ligne qui déconne dans la config
		size_t commentPos = line.find('#'); //check pour le # comme ça on peut mettre des comments dans le config file (le luxe!)
		if (commentPos != std::string::npos) line = line.substr(0, commentPos); //si on trouve un # on découpe la ligne  et on garde que du debut jusqu'au #
		std::string processedLine; //une boite comme tant d'autres, j'adore les boites
		for (size_t i = 0; i < line.length(); ++i) {
			if (line[i] == '{' || line[i] == '}' || line[i] == ';') { //on cherche les characteres {, } et ; 
				processedLine += ' '; processedLine += line[i]; processedLine += ' '; //on met des espaces pour se faciliter la vie aprés pour le split
			} else processedLine += line[i]; //si rien de tout cela bah, on fait... rien?
		}
		 _configStream << processedLine << '\n'; //on tappe la ligne dans ConfigStream
	}
	file.close(); //on ferme le fichier
	_lineNumber = 0; // on reset le numero de ligne
}

// Parser d'un block individuel de serveur
void ConfigParser::parseServerBlock(ServerConfig& config_out) {
	Server currentServer; // on crée la boiboite


	if (!getNextToken()) { // lire le token qui vient juste aprés serveur
		throw syntaxError("Expected '{' after 'server' keyword, but found end of file."); //si on trouve rien
	}
	expectToken("{"); // on check si c'est bien un {

	// on itere pour lire les token un par un et check si c'est pas un }
	while (getNextToken() && _currentToken != "}") {
		if (_currentToken == "listen")                parseListen(currentServer);
		else if (_currentToken == "server_name")      parseServerName(currentServer);
		else if (_currentToken == "client_max_body_size") parseClientMaxBodySize(currentServer);
		else if (_currentToken == "error_page")       parseErrorPage(currentServer);
		else if (_currentToken == "location")         parseLocationBlock(currentServer);
		else {
			throw syntaxError("Unknown directive '" + _currentToken + "' inside server block.");
		}
	}
	//Theoriquement, a ce moment de la loop on devrait être en fin de block
	expectToken("}"); // est-ce qu'on a bien la fermeture du block?

	try { //on essaye d'ajouter le serveur?
		config_out.addServer(currentServer);
	} catch (const std::exception& e) {
		throw syntaxError("Failed to add parsed server block: " + std::string(e.what()));
	}
}

// Prends la reference du serveur et lui donne toutes les location qui lui sont propres
void ConfigParser::parseLocationBlock(Server& server) {
	Location currentLocation; // on crée la boiboite

	if (!getNextToken()) { //check si c'est pas vide
		throw syntaxError("Expected location path after 'location' keyword.");
	}
	try {
		currentLocation.setPath(_currentToken);
	} catch (const std::exception& e) {
		throw syntaxError("Invalid location path '" + _currentToken + "': " + e.what());
	}


	if (!getNextToken()) {
		throw syntaxError("Expected '{' after location path '" + currentLocation.getPath() + "', but found end of file.");
	}
	expectToken("{"); //check si on a un { pour lire la suite de config de la location

	while (getNextToken() && _currentToken != "}") { //on parse le contenu 
		if (_currentToken == "methods")						parseMethods(currentLocation);
		else if (_currentToken == "root")					parseRoot(currentLocation);
		else if (_currentToken == "autoindex")				parseAutoindex(currentLocation);
		else if (_currentToken == "index")					parseIndex(currentLocation);
		else if (_currentToken == "cgi_pass")				parseCgiPass(currentLocation);
		else if (_currentToken == "upload_enable")			parseUploadEnable(currentLocation);
		else if (_currentToken == "upload_store")			parseUploadStore(currentLocation);
		else if (_currentToken == "return")					parseReturn(currentLocation);
		else if (_currentToken == "client_max_body_size")	parseClientMaxBodySize(currentLocation);
		else {
			throw syntaxError("Unknown directive '" + _currentToken + "' inside location block '" + currentLocation.getPath() + "'.");
		}
	}

	expectToken("}"); // on cherche le } pour fermer le block

	try {
		server.addLocation(currentLocation); //on assigne la location au server
	} catch (const std::exception& e) {
		throw syntaxError("Failed to add parsed location block '" + currentLocation.getPath() + "': " + std::string(e.what()));
	}
}

// convertit une chaîne en long utilisé pour convertir les ports, les redirections et les codes d'erreur en long
long ConfigParser::stringToLong(const std::string& s, bool& ok) {
    ok = false;

    if (s.empty()) return 0;

    const char* cstr = s.c_str();
    for (size_t i = 0; i < s.length(); ++i) {
        if (!std::isdigit(cstr[i]) && !(i == 0 && cstr[i] == '-'))
            return 0;
    }
    errno = 0;
    char* endptr;
    long val = std::strtol(cstr, &endptr, 10);
    if (errno == ERANGE || *endptr != '\0' || endptr == cstr)
        ok = false;
    else
        ok = true;
    return val;
}

// Convertit une chaîne en size_t, utilisé pour gerer les tailles
size_t ConfigParser::stringToSizeT(const std::string& s, bool& ok) {
    ok = false;
    if (s.empty()) return 0;
    const char* cstr = s.c_str();
    for (size_t i = 0; i < s.length(); ++i) {
        if (!std::isdigit(cstr[i])) {
            return 0;
        }
    }
    errno = 0;
    char* endptr;
    unsigned long val = std::strtoul(cstr, &endptr, 10);
    if (errno == ERANGE || *endptr != '\0' || endptr == cstr) {
        ok = false;
    } else {
        if (val > std::numeric_limits<size_t>::max()) {
            errno = ERANGE;
            ok = false;
        } else {
            ok = true;
        }
    }

    return static_cast<size_t>(val);
}

// fonction pour lire les ports associés a un block serveur
void ConfigParser::parseListen(Server& server) {
	if (!getNextToken()) {
		throw syntaxError("Expected port number after 'listen'.");
	}
	bool ok;
	long port_l = stringToLong(_currentToken, ok); //on convertit le port en long et on le stock dans une boite temporaire
	if (!ok || port_l < 0 || port_l > std::numeric_limits<unsigned short>::max()) { //check si c'est un port valable 0 < port < 65535
		throw syntaxError("Invalid port number '" + _currentToken + "'.");
	}
	try {
		server.addListenPort(static_cast<int>(port_l)); //si oui on tente de l'ajouter
	} catch (const std::exception& e) {
		throw syntaxError("Failed to add listen port " + intToStringParser(static_cast<int>(port_l)) + ": " + e.what());
	}
	expectSemicolon(); // on saute le ;
}

//fonction pour parser le nom (ou les noms) du serveur
void ConfigParser::parseServerName(Server& server) {
	while (getNextToken() && _currentToken != ";") {
		try {
			server.addServerName(_currentToken);
		} catch (const std::exception& e) {
			throw syntaxError("Invalid server name '" + _currentToken + "': " + e.what());
		}
	}
	expectToken(";"); 
}

//fonction pour lire le ClientMaxBodySize
void ConfigParser::parseClientMaxBodySize(Server& server) {
	if (!getNextToken()) {
		throw syntaxError("Expected size value after 'client_max_body_size'.");
	}
	size_t size;
	try {
		size = parseSizeString(_currentToken);
	} catch (const std::exception& e) {
		throw syntaxError("Invalid size value '" + _currentToken + "' for client_max_body_size: " + e.what());
	}
	try {
		server.setClientMaxBodySize(size);
	} catch (const std::exception& e) {
		throw syntaxError(std::string("Failed to set client_max_body_size: ") + e.what());
	}
	expectSemicolon();
}
//la même en mode overload
void ConfigParser::parseClientMaxBodySize(Location& location) { 
	if (!getNextToken()) {
		throw syntaxError("Expected size value after 'client_max_body_size'.");
	}
	size_t size;
	try {
		size = parseSizeString(_currentToken);
	} catch (const std::exception& e) {
		throw syntaxError("Invalid size value '" + _currentToken + "' for client_max_body_size in location '" + location.getPath() + "': " + e.what());
	}
	try {
		location.setClientMaxBodySize(size);
	} catch (const std::exception& e) {
		throw syntaxError(std::string("Failed to set client_max_body_size in location '" + location.getPath() + "': ") + e.what());
	}
	expectSemicolon();
}

//fonction pour parser les pages d'erreur
void ConfigParser::parseErrorPage(Server& server) {
	std::vector<int> codes;
	std::string errorPath;
	while (getNextToken() && _currentToken != ";" && (_currentToken.empty() || _currentToken[0] != '/')) {
		bool ok;
		long code_l = stringToLong(_currentToken, ok);
		if (!ok || code_l < 100 || code_l > 599) {
			throw syntaxError("Invalid HTTP status code '" + _currentToken + "' for error_page.");
		}
		codes.push_back(static_cast<int>(code_l));
	}
	if (codes.empty()) {
		throw syntaxError("No status codes provided for error_page directive.");
	}
	if (_currentToken == ";") {
		 throw syntaxError("Expected error page path after status code(s).");
	}

	errorPath = _currentToken;
	for (size_t i = 0; i < codes.size(); ++i) {
		try {
			server.addErrorPage(codes[i], errorPath);
		} catch (const std::exception& e) {
			throw syntaxError("Failed to set error page for code " + intToStringParser(codes[i]) + ": " + e.what());
		}
	}
	expectSemicolon();
}

//fonction pour parser les methodes GET, DELETE ET POST
void ConfigParser::parseMethods(Location& location) {
	// std::cout << "[DEBUG] Parsing method: '" << _currentToken << "'" << std::endl;
	while (getNextToken() && _currentToken != ";") {
		try {
			location.addMethod(_currentToken);
		} catch (const std::exception& e) {
			throw syntaxError("Invalid HTTP method '" + _currentToken + "': " + e.what());
		}
	}
	expectToken(";");
}

//fonction pour parser le root de chaque serv 
void ConfigParser::parseRoot(Location& location) {
	if (!getNextToken()) {
		throw syntaxError("Expected path value after 'root'.");
	}
	try {
		location.setRoot(_currentToken);
	} catch (const std::exception& e) {
		throw syntaxError("Invalid root path '" + _currentToken + "': " + e.what());
	}
	expectSemicolon();
}

//fonction pour parser si on affiche un fichier par defaut
void ConfigParser::parseAutoindex(Location& location) {
	if (!getNextToken()) {
		throw syntaxError("Expected 'on' or 'off' after 'autoindex'.");
	}
	bool value;
	if (_currentToken == "on") {
		value = true;
	} else if (_currentToken == "off") {
		value = false;
	} else {
		throw syntaxError("Invalid value '" + _currentToken + "' for autoindex. Expected 'on' or 'off'.");
	}
	location.setAutoindex(value);
	expectSemicolon();
}

//fonction pour choisir quel fichier servir en tant qu'index
void ConfigParser::parseIndex(Location& location) {
	while (getNextToken() && _currentToken != ";") {
		 try {
			location.addIndexFile(_currentToken);
		} catch (const std::exception& e) {
			throw syntaxError("Invalid index file name '" + _currentToken + "': " + e.what());
		}
	}
	 expectToken(";");
}

//fonction pour parser les extension cgi et ou aller chercher l'executbale
void ConfigParser::parseCgiPass(Location& location) {
    // Syntaxe : cgi_pass .php /usr/bin/php-cgi .py /usr/bin/python3;
    
    while (getNextToken() && _currentToken != ";") {
        std::string extension = _currentToken;
        
        if (!getNextToken() || _currentToken == ";") {
            throw syntaxError("Expected CGI interpreter path after extension '" + extension + "'.");
        }
        
        std::string interpreter = _currentToken;
        
        try {
            location.addCgiConfig(extension, interpreter);
            // std::cout << "[DEBUG] Added CGI: " << extension << " → " << interpreter << std::endl;
        } catch (const std::exception& e) {
            throw syntaxError("Invalid cgi_pass parameters: " + std::string(e.what()));
        }
    }
    
    expectToken(";");
}

//fonction pour parser si on permet les upload ou pas
void ConfigParser::parseUploadEnable(Location& location) {
	if (!getNextToken()) {
		throw syntaxError("Expected 'on' or 'off' after 'upload_enable'.");
	}
	bool value;
	if (_currentToken == "on") {
		value = true;
	} else if (_currentToken == "off") {
		value = false;
	} else {
		throw syntaxError("Invalid value '" + _currentToken + "' for upload_enable. Expected 'on' or 'off'.");
	}
	location.setUploadEnable(value);
	expectSemicolon();
}

//fonction pour parser ou on va stocker ce qu'on upload
void ConfigParser::parseUploadStore(Location& location) {
	if (!getNextToken()) {
		throw syntaxError("Expected directory path after 'upload_store'.");
	}
	try {
		location.setUploadStore(_currentToken);
	} catch (const std::exception& e) {
		throw syntaxError("Invalid upload store path '" + _currentToken + "': " + e.what());
	}
	expectSemicolon();
}

//fonction pour pour parser le code retourné pour les redirections
void ConfigParser::parseReturn(Location& location) {
	int code;
	std::string url;
	if (!getNextToken() || _currentToken == ";") {
		throw syntaxError("Expected HTTP status code after 'return'.");
	}
	bool ok;
	long code_l = stringToLong(_currentToken, ok); 
	if (!ok || code_l < 100 || code_l > 599) {
		std::cerr << "Warning: Return code " << code_l << " may be invalid." << std::endl;
		if (!ok || code_l < 100 || code_l > 599) {
			throw syntaxError("Invalid status code '" + _currentToken + "' for return directive.");
		}
	}
	code = static_cast<int>(code_l);

	if (!getNextToken()) {
		throw syntaxError("Expected URL or ';' after return code.");
	}
	if (_currentToken == ";") {
		url = ""; 
	} else {
		url = _currentToken; 
		expectSemicolon(); 
	}

	try {
		location.setReturn(code, url);
	} catch (const std::exception& e) {
		throw syntaxError("Invalid return directive parameters: " + std::string(e.what()));
	}

	if (url.empty()) {
		expectToken(";");
	}
}

//fonction pour transformer un taille avec text en pure chiffre genre 8m, 42g, 19k
size_t ConfigParser::parseSizeString(const std::string& sizeStr) {
	if (sizeStr.empty()) {
		throw std::invalid_argument("Size string is empty.");
	}
	char suffix = std::tolower(sizeStr[sizeStr.length() - 1]);
	std::string numberPart = sizeStr;
	size_t multiplier = 1;

	if (std::isalpha(suffix)) {
		numberPart = sizeStr.substr(0, sizeStr.length() - 1);
		switch (suffix) {
			case 'k': multiplier = 1024; break;
			case 'm': multiplier = 1024 * 1024; break;
			case 'g': multiplier = 1024 * 1024 * 1024; break;
			default:
				throw std::invalid_argument("Invalid size suffix '" + std::string(1, suffix) + "'. Use 'k', 'm', or 'g'.");
		}
	}
	if (numberPart.empty()) {
		throw std::invalid_argument("Missing number before size suffix.");
	}
	bool ok;
	size_t value = stringToSizeT(numberPart, ok);
	if (!ok) {
		if (errno == ERANGE) throw std::overflow_error("Size number part is too large.");
		else throw std::invalid_argument("Invalid number format '" + numberPart + "'.");
	}
	size_t maxValue = std::numeric_limits<size_t>::max();
	if (multiplier > 1 && value > maxValue / multiplier) {
		throw std::overflow_error("Size value calculation exceeds maximum size_t.");
	}

	return value * multiplier;
}


// Get Next LIne mais juste avec des token
bool ConfigParser::getNextToken() {
	char ch;
	while (_configStream.peek() != EOF && std::isspace(_configStream.peek())) {//check si on a un espace ou une fin de fichier au char suivant
		ch = _configStream.get(); //on skip l'espace
		if (ch == '\n') {
			_lineNumber++; // on incremente le numero de ligne
		}
	}
	if (_configStream.peek() == EOF) { //on check si le char suivant est la fin du fichier
		 _currentToken = "";
		 return false; //si on est a la fin du fichier on sort, on sort
	}
	if (_configStream >> _currentToken) {
		// Debug: Show the token read
		// std::cout << "[DEBUG] getNextToken(): Read Token -> '" << _currentToken << "' (Line ~" << _lineNumber + 1 << ")" << std::endl;
		return true;
	} else {
		// Handle potential stream errors if >> fails but not EOF
		_currentToken = "";
		return false;
	}
}

//check si le token correspond a qqchose, principalement utilisé pour check les { et }
void ConfigParser::expectToken(const std::string& expected) {
	if (_currentToken != expected) {
		throw syntaxError("Expected token '" + expected + "' but found '" + _currentToken + "'.");
	}
}

// Consumes the current token if it matches; returns true if consumed, false otherwise.
// Note: This doesn't advance the token stream automatically.
bool ConfigParser::consumeToken(const std::string& expected) {
	 return _currentToken == expected;
 }

//check si le toekn suivant est un ; , fonction independant parcequ'on veut qu'elle renvoie un message
void ConfigParser::expectSemicolon() {
	if (!getNextToken()) {
		throw syntaxError("Expected ';' at the end of the directive, but found end of file.");
	}
	expectToken(";");
}

//fonction pour renvoyer un message avec le numero de ligne
std::runtime_error ConfigParser::syntaxError(const std::string& message) {
	std::stringstream ss;
	ss << "Config syntax error near line " << (_lineNumber + 1) << ": " << message;
	return std::runtime_error(ss.str());
}