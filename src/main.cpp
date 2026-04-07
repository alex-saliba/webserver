#include <iostream>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <exception>
#include <cstdlib>
#include "webserv.hpp"


int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << (argc > 0 ? argv[0] : "webserver_test") << " <config_file_path>" << std::endl; //classic
        return EXIT_FAILURE;
    }
    std::string configFilePath = argv[1];
    std::cout << "Attempting to parse configuration file: " << configFilePath << std::endl;

    try { //mon tout premier try ever je pense!
        ConfigParser parser(configFilePath);
        ServerConfig config; // on crée un classe pour la config du server
        parser.parse(config); // on la donne au parser pour qu'il la ... parse!
        std::cout << "Configuration parsed successfully!" << std::endl;
        // displayFullConfig(config); //fonction de debug pour afficher les serveurs, 
         
        std::vector<Server> servers = config.getServers();
        Webserv webserv; // create the webserv object
		
		std::cout << "----------------------------------------" << std::endl;
		std::cout << "Starting WebServ..." << std::endl;

        webserv.run(servers); // start event handling passing the config servers

    } catch (const std::exception& e) {
        std::cerr << "\nError parsing configuration: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    //On lance le serveur toussa toussa ici


    return EXIT_SUCCESS;
}
