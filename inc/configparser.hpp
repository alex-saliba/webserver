#ifndef CONFIGPARSER_HPP
#define CONFIGPARSER_HPP

#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <stdexcept>
#include "serverconfig.hpp"

//class pour le parser de configuration
class ConfigParser {
private:
    ConfigParser(const ConfigParser&);
    ConfigParser& operator=(const ConfigParser&);

    std::string _filename;
    std::stringstream _configStream;
    std::string _currentToken;
    size_t _lineNumber; 

    void readAndPreprocessFile();
    void parseServerBlock(ServerConfig& config_out);
    void parseLocationBlock(Server& server);

    void parseListen(Server& server);
    void parseServerName(Server& server);
    void parseClientMaxBodySize(Server& server);
    void parseClientMaxBodySize(Location& location);
    void parseErrorPage(Server& server);
    void parseMethods(Location& location);
    void parseRoot(Location& location);
    void parseAutoindex(Location& location);
    void parseIndex(Location& location);
    void parseCgiPass(Location& location);
    void parseUploadEnable(Location& location);
    void parseUploadStore(Location& location);
    void parseReturn(Location& location);

    //fonctions utilitaires
    bool getNextToken();
    void expectToken(const std::string& expected);
    bool consumeToken(const std::string& expected);
    void expectSemicolon();
    size_t parseSizeString(const std::string& sizeStr);
    std::runtime_error syntaxError(const std::string& message);
    long stringToLong(const std::string& s, bool& ok);
    size_t stringToSizeT(const std::string& s, bool& ok);

public:
    explicit ConfigParser(const std::string& filename);
    void parse(ServerConfig& config_out);
};

#endif