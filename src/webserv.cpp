// #include "webserv.hpp"
// #include "utils_webserv.hpp"
// #include "methods/get.hpp"
// #include "methods/post.hpp"
// #include "methods/delete.hpp"
// #include "methods/cgi.hpp"


// // TODOS
// // 1. Check exercise subject about 1 read per loop

// Webserv::Webserv() : epoll_fd(-1), events(MAX_EVENTS) {  // constructor, set to -1 for initial safety
// 	// Preallocate vector to the max events your epoll (epoll_wait) instance will handle at once
// 	// events(MAX_EVENTS) needed for epoll_wait()
// }

// Webserv::~Webserv() { // destructor
// 	// close the open file descriptors
// }

// void Webserv::run(std::vector<Server> &servers) {

// 	std::set<int> int_set = servers[0].getListenPorts();

// 	// Create a server_fd socket for each listening port by passing all servers.
// 	createServerSocket(servers);
// 	// Create an epoll instance and add all server_fd sockets.
// 	setupEpoll(servers);

// 	std::cout << "🔥 WebServ ready - accepting connections!" << std::endl;
// 	eventLoop(servers);
	
// }

// bool Webserv::isServerFd(int fd, std::vector<Server> &servers) {
// 	// loop over the entire vector
// 	for (size_t i = 0; i < servers.size(); i++) {
// 		// check if individual vector contains the fd
// 		const std::vector<int>& fds = servers[i].getServerFd();
// 		if (std::find(fds.begin(), fds.end(), fd) != fds.end()) {
// 			return (true);
// 		}
// 	}
// 	return (false);
// }

// Server* findServerByServerFd(int fd, std::vector<Server> &servers) {
// 	for (size_t i = 0; i < servers.size(); i++) {
// 		const std::vector<int>& server_fds = servers[i].getServerFd();
// 		if (std::find(server_fds.begin(), server_fds.end(), fd) != server_fds.end()) {
// 			return (&servers[i]);
// 		}
// 	}
// 	return (NULL);
// }

// Server* findServerByClientFd(int fd, std::vector<Server> &servers) {
// 	// find which server the fd belongs to by iterating on the map

// 	// iterate over the map of each server
// 	for (size_t i = 0; i < servers.size(); ++i) {
// 		std::map<int, Client> &clients_map = servers[i].getClientData();
// 		std::map<int, Client>::iterator it = clients_map.find(fd); // get iterator to first match

// 		if (it != clients_map.end()) {
// 			// element found
// 			return (&servers[i]);
// 		}
// 	}
// 	return (NULL);
// }

// void Webserv::cleanupClient(Server* server, int client_fd) {
//     if (client_fd >= 0) {

// 		// close client_fd
// 		close(client_fd);

// 		// remove the file descriptor from the epoll
// 		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_fd, NULL);

// 		// delete the client from the map
// 		if (!server->removeClientData(client_fd)) {  // Remove client from map
// 			std::cerr << "Failed to remove client fd " << client_fd << ", not found in map\n";
// 		}
// 	}
// }

// void Webserv::eventLoop(std::vector<Server> &servers) {
// 	try {
// 		std::cout << "🔄 Event loop started - monitoring " << servers.size() << " server(s)" << std::endl;
// 		std::cout << "----------------------------------------" << std::endl;
// 		while (true) {
// 			int num_events = epoll_wait(epoll_fd, events.data(), MAX_EVENTS, -1);
// 			if (num_events == -1) {
// 				throw std::runtime_error("Error epoll_wait: " + std::string(strerror(errno)));
// 			}
// 			for (int i = 0; i < num_events; i++) { // Iterate over the found events.
// 				int fd = events[i].data.fd; // Get the fd of current triggered event.
// 				Server* server = NULL; // Initialize to NULL.

// 				// First, try to find the server associated with this FD.
// 				if (isServerFd(fd, servers)) {
// 					server = findServerByServerFd(fd, servers);
// 				} else {
// 					server = findServerByClientFd(fd, servers);
// 				}

// 				if (!server) {
// 					// This FD is not associated with any known server or client, handle as unknown.
// 					close(fd);
// 					throw std::runtime_error("Error FD not mapped to a known server or client: " + std::string(strerror(errno)));
// 				}

// 				// --- Server Socket Event (New Connection) ---
// 				if (isServerFd(fd, servers)) { // If it is the server_fd, means that there are new clients to accept.
// 					while (true) { // Inner loop stops when all connections have been accepted (EAGAIN) or when actual error of accept().
// 						int client_fd = accept(fd, NULL, NULL); // Fd has a possible backlog of multiple requests on that server_fd.
// 						if (client_fd == -1) {
// 							if (errno == EAGAIN || errno == EWOULDBLOCK) {
// 								break; // No more incoming connections to accept.
// 							} else {
// 								perror("Accept failed");
// 								break;
// 							}
// 						}

// 						std::cout << "\n👤 New client connected: fd " << client_fd << std::endl;

// 						if (fcntl(client_fd, F_SETFL, O_NONBLOCK) < 0) { // Set client_fd to non-blocking.
// 							close(client_fd);
// 							throw std::runtime_error("Error setting O_NONBLOCK: " + std::string(strerror(errno)));
// 						}
						
// 						// Add to epoll instance for tracking.
// 						struct epoll_event event;
// 						event.events = EPOLLIN | EPOLLET; // We are interested in read (incoming connections).
// 						event.data.fd = client_fd;

// 						if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event) < 0) { // Copies local event variable into kernel.
// 							perror("epoll_ctl failed");
// 							close(client_fd);
// 							continue; // If adding to epoll fails go to next iteration instead of crashing.
// 						}
// 						// Add the client to the Client Map, only if epoll_ctl succeeded.
// 						server->addClient(client_fd, Client(client_fd)); // Add a new Client class to the map structure based on the client_fd.
// 						std::cout << "Client_fd added to Epoll." << std::endl;
// 					}
// 				}
// 				else { // --- Client Socket Event --- 
// 					// If the fd which triggered event is a client_fd, there is HTTP request data is ready to be read.
// 					// Client is inside the MAP of each SERVER, accessed via its client_fd
// 					// Get the correct client class using the fd of the triggered event.
// 					Client& client = server->getClientData()[fd];
					
					
// 					// TODOS:
// 					// 1. [DONE] Finish EPOLLIN & EPELLOUT code
// 					// 2. Account for header buffer and body buffer
// 					// 3. Finish isHttpRequestComplete()
// 					// 4. Start ParseHttpRequest() --> check for errors in headers formation etc> + store the data in a logical place, account for multiple possible requests
// 					// How to get rid of the previously parsed request that we dont need anymore.
// 					// 5. Check how to use Locations and path data --> needed for my part?
					
// 					// 1. Handle EPOLLIN (Read Events)

// 					if (events[i].events & EPOLLIN) {
// 						while (true) { // Loop to read all available data in edge-triggered mode.
// 							char temp_buffer[16384]; // 16 Kb
// 							int bytes_read = recv(fd, temp_buffer, sizeof(temp_buffer), 0); // Read sizeof buffer bytes.

// 							if (bytes_read > 0) {
// 								client.appendToReadBuffer(temp_buffer, bytes_read); // No need to empty the buffer before the next iteration because we don't use up to bytes_read each time.
// 								if (client.isBufferTooLarge()) { // avoid Denial of Service (DOS) from buffer overflow by a client
// 									std::cerr << "Client buffer too large, closing connection\n";
// 									cleanupClient(server, fd);
// 									break;
// 								}
// 								while (client.isHttpRequestComplete()) {
// 									try {
// 										// Step 1: Parse the request
// 										if (!client.parseHttpRequest()) {
// 											// Requête HTTP invalide
// 											Response error_response = Response::createErrorResponse(400, "Bad Request");
// 											client.setResponseToSend(error_response.toString());
// 										} else {
// 										//  client.handleHttpRequest(server); // Verifier les locations et les methode acceptees.
										
// 										// pass in the server, so we can call getServerLocations (vector of locations) + matchLocation();

// 										// CHECK IF THE LOCATIONS REQUESTED IS VALID BASED ON THE CONFIG FILE.


// 										// handleHttpRequest(client);  // uses method, path, etc.
// 										// client.clearProcessedRequest();  // removes it from read_buffer
//                                         // client.generateResponse(server); // Generates the response based on parsed request


// 										// NECESSARY EPOLL PART before sending

//                                         // Once a response is generated, we are ready to send it
//                                         // Update epoll to listen for write events
//                                         // struct epoll_event event_mod;
//                                         // event_mod.events = EPOLLIN | EPOLLOUT | EPOLLET; // Now interested in both read and write
//                                         // event_mod.data.fd = fd;
//                                         // if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event_mod) == -1) {
//                                         //     perror("epoll_ctl MOD EPOLLOUT failed");
//                                         //     cleanupClient(server, fd);
//                                         //     return; // Fatal error for this client
// 										// }
// 										// Requête HTTP valide - générer la réponse appropriée

// 										std::cout << "📥 " << client.getMethod() << " " << client.getRequestPath() << " from client " << fd << std::endl;

// 										Response response;
// 										// std::cout << "[DEBUG] Request parsed successfully" << std::endl;
// 										std::string method = client.getMethod();
										
// 										if (isCgiRequest(client, *server)) {
//     										response = handleCgiRequest(client, *server);
// 										} else {
// 											if (method == "GET") {
// 												response = handleGetRequest(client, *server);
// 											} else if (method == "POST") {
// 												response = handlePostRequest(client, *server);
// 											} else if (method == "DELETE") {
// 												response = handleDeleteRequest(client, *server);
// 											} else {
// 												response = Response::createErrorResponse(405, "Method Not Allowed");
// 											}
// 										}
										
// 										// Stocker la réponse dans le client
// 										client.setResponseToSend(response.toString());
// 										}
// 										// Modifier epoll pour écouter les événements d'écriture
// 										struct epoll_event event_mod;
// 										event_mod.events = EPOLLIN | EPOLLOUT | EPOLLET;
// 										event_mod.data.fd = fd;
// 										if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event_mod) == -1) {
// 											perror("epoll_ctl MOD EPOLLOUT failed");
// 											cleanupClient(server, fd);
// 											break;
// 										}
										
// 										std::cout << "Response generated for client " << fd << std::endl;
// 										// AJOUTER CES LIGNES - Nettoyer la requête traitée du buffer
// 										// Trouver la fin de la requête HTTP (\r\n\r\n)
// 										client.clearProcessedRequest();
									
// 									} catch (const std::exception &e) {
// 										std::cerr << "Error processing request for client " << fd << ": " << e.what() << std::endl;
//                                         cleanupClient(server, fd);
//                                         break; // Stop processing further requests from this client.
// 									}
// 								}
// 							} else if (bytes_read == 0) { // Client disconnected.
// 								std::cout << "👋 Client " << fd << " disconnected" << std::endl;
//                                 cleanupClient(server, fd);
//                                 break; // Exit recv loop.
// 							} else { // bytes_read == -1
// 								if (errno == EAGAIN || errno == EWOULDBLOCK) {
// 									// No more data to read for now, break from inner recv loop.
//                                     break;
// 								} else {
// 									perror("recv failed");
//                                     cleanupClient(server, fd);
//                                     // Consider throwing an error here if it's truly unrecoverable
//                                     // For now, cleanup and continue to next event
//                                     break;
// 								}
// 							}
// 						}	// End of while(true) recv loop
//                     } 	// End of EPOLLIN handling

// 					// 2. Handle EPOLLOUT (Write Events).
// 					// if (events[i].events & EPOLLOUT) {
// 						// TODO: Implement functions below in PART 3 (Jim).

//                         // Only try to send if a response is ready and not fully sent
//                         // if (client.hasResponseToSend() && !client.isResponseFullySent()) {
//                         //     // Call a method on Client that handles the actual send() loop
//                         //     // It will return true if fully sent, false if more data is pending
//                         //     bool fully_sent = client.sendPendingResponse();
//                         //     if (fully_sent) {
//                         //         std::cout << "Response fully sent to client " << fd << std::endl;
//                         //         // Response sent, now remove EPOLLOUT from events for this FD
//                         //         struct epoll_event event_mod;
//                         //         event_mod.events = EPOLLIN | EPOLLET; // Back to just reading for next request
//                         //         event_mod.data.fd = fd;
//                         //         if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event_mod) == -1) {
//                         //             perror("epoll_ctl MOD EPOLLIN failed after send");
//                         //             cleanupClient(server, fd);
//                         //         }
//                         //         client.clearSentResponse(); // Reset client state for next request
//                         //     }
//                         //     // If not fully sent, do nothing; epoll_wait will trigger EPOLLOUT again when buffer is ready
//                         // }
                    
// 					// 2. Handle EPOLLOUT (Write Events).
// 					if (events[i].events & EPOLLOUT) {
// 						std::cout << "EPOLLOUT triggered for client " << fd << std::endl;
// 						// Envoyer la réponse si elle est prête
// 						if (client.hasResponseToSend() && !client.isResponseFullySent()) {
// 							bool fully_sent = client.sendPendingResponse(fd);
// 							if (fully_sent) {
// 								std::cout << "📤 Response sent to client " << fd << std::endl;
            
// 								// Retour en mode lecture seule
// 								struct epoll_event event_mod;
// 								event_mod.events = EPOLLIN | EPOLLET;
// 								event_mod.data.fd = fd;
// 								if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event_mod) == -1) {
// 									perror("epoll_ctl MOD EPOLLIN failed after send");
// 									cleanupClient(server, fd);
// 								} else {
// 									client.clearSentResponse(); // Reset pour la prochaine requête
// 								}
// 							}
// 							// Si pas complètement envoyé, epoll_wait va retriggerer EPOLLOUT
//     					}
// 					}
// 					// 3. Handle connection closure/errors (EPOLLRDHUP, EPOLLHUP, EPOLLERR)
//                     if (events[i].events & (EPOLLRDHUP | EPOLLHUP | EPOLLERR)) {
//                         std::cerr << "Client connection error or hangup for FD: " << fd << std::endl;
//                         cleanupClient(server, fd);
//                     }

// 					// End of client_fd handling.
// 				}	// End of for (num_events) loop.
// 			}	// End of while(true) eventLoop.
// 		}
// 	} catch (const std::exception &e) {
// 		std::cerr << "Fatal error in event loop: " << e.what() << std::endl;
// 		// optional: cleanup logic before exiting
// 		exitCloseAllServerFds(servers);
// 		// close all clientFds ?
// 		exit(EXIT_FAILURE);
// 	}
// }


// void Webserv::setupEpoll(std::vector<Server> &servers) {
// 	int server_fd;

// 	try {
// 		// create an epoll instance
// 		epoll_fd = epoll_create1(0);
// 		if (epoll_fd < 0) {
// 			throw std::runtime_error(std::string("epoll_create1 failed: ") + strerror(errno));
// 		}

// 		// iterate through for each server
// 		for (std::vector<Server>::iterator server_it = servers.begin(); server_it != servers.end(); ++server_it) {

// 			// iterate through each server_fd
// 			for (std::vector<int>::const_iterator server_fd_it = server_it->getServerFd().begin(); server_fd_it != server_it->getServerFd().end(); ++server_fd_it) {
// 				server_fd = *server_fd_it;

// 				struct epoll_event event = {}; // zero intialises the event struct.
// 				event.events = EPOLLIN; // we are interested in read (incoming connections)
// 				event.data.fd = server_fd;

// 				if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &event) < 0) { // copies local event variable into kernel
// 					throw std::runtime_error("epoll_ctl failed: " + std::string(strerror(errno)));
// 				}
// 				std::cout << "Server[" << server_it - servers.begin() + 1 << "]: Successfully added server_fd " << server_fd << " to Epoll." << std::endl;
// 			}
// 		}
// 		std::cout << "Epoll setup complete." << std::endl;
// 	} catch (const std::exception &e) {
// 		std::cerr << "Epoll setup failed: " << e.what() << std::endl;
// 		if (epoll_fd >= 0) {
// 			close (epoll_fd);
// 		}
// 		exit(EXIT_FAILURE);
// 	}
// }

// void Webserv::createServerSocket(std::vector<Server> &servers) {

// 	int server_fd;
// 	struct sockaddr_in server_addr; // struct defined in <netinet/in.h>

// 	try {
// 		// iterate over server vector config. if only 1 server, then vector size is 1.
// 		for (std::vector<Server>::iterator servers_it = servers.begin(); servers_it != servers.end(); ++servers_it) {

// 			// iterate over number of ports in servers vector
// 			std::set<int> listen_ports = servers_it->getListenPorts(); // returns a set of all the ports in that server
// 			for (std::set<int>::iterator port_it = listen_ports.begin(); port_it != listen_ports.end(); ++port_it) {

// 				// One server_fd for each port to listen to
// 				server_fd = socket(AF_INET, SOCK_STREAM, 0); // creates a new TCP socket using IPV4
// 				if (server_fd < 0) {
// 					throw std::runtime_error("Error creating server_fd: " + std::string(strerror(errno)));
// 				}

// 				// allows the socket to reuse the address and port if they are in the TIME_WAIT state.
// 				int opt = 1;
// 				if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
// 					close(server_fd);
// 					throw std::runtime_error("Error setting SO_REUSEADDR: " + std::string(strerror(errno)));
// 				}

// 				// Set non-blocking mode
// 				if (fcntl(server_fd, F_SETFL, O_NONBLOCK) < 0) { // server will not pause when waiting for data.
// 					close(server_fd);
// 					throw std::runtime_error("Error setting O_NONBLOCK: " + std::string(strerror(errno)));
// 				}

// 				// Initialize with zeros the server address struct
// 				memset(&server_addr, 0, sizeof(server_addr));

// 				// Store information inside server_addr struct to port
// 				server_addr.sin_family = AF_INET;
// 				server_addr.sin_addr.s_addr = INADDR_ANY;
// 				server_addr.sin_port = htons(*port_it);

// 				// Bind the server socket server_fd to the data in server_addr
// 				if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
// 					close(server_fd);
// 					throw std::runtime_error("Error bind() failed on port: " + std::string(strerror(errno)));
// 				}

// 				// Start listening for incoming connections
// 				if (listen(server_fd, SOMAXCONN) < 0) { // can now accept SOMAXCONN number of incoming connections
// 					close(server_fd);
// 					throw std::runtime_error("Error listen() failed: " + std::string(strerror(errno)));
// 				}

// 				servers_it->addServerFd(server_fd);
// 				std::cout << "Added server_fd: "<< server_fd << " for the port " << *port_it << " to the servers_fd_vector" << std::endl;
// 				std::cout << "Server listening on port: " << *port_it << std::endl;
// 			}
// 		}
// 	}
// 	catch (const std::exception &e) {
// 		std::cerr << "Server setup failed: " << e.what() << std::endl;
// 		exitCloseAllServerFds(servers);
// 		exit(EXIT_FAILURE);
// 	}
// }


// // // Helper function to set a socket to non-blocking mode
// // void set_non_blocking(int fd) {
// //     int flags = fcntl(fd, F_GETFL, 0);
// //     fcntl(fd, F_SETFL, flags | O_NONBLOCK);
// // }

// // // Helper function to add a socket to the epoll instance
// // void add_to_epoll(int epoll_fd, int fd) {
// //     epoll_event ev;
// //     ev.events = EPOLLIN | EPOLLET; // Edge-triggered, read events
// //     ev.data.fd = fd;
// //     if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &ev) == -1) {
// //         perror("Failed to add fd to epoll");
// //         exit(1);
// //     }
// // }

#include "webserv.hpp"
#include "utils_webserv.hpp"
#include "methods/get.hpp"
#include "methods/post.hpp"
#include "methods/delete.hpp"
#include "methods/cgi.hpp"

Webserv::Webserv() : epoll_fd(-1), events(MAX_EVENTS) {}

Webserv::~Webserv() {
    if (epoll_fd >= 0) {
        close(epoll_fd);
    }
}

void Webserv::run(std::vector<Server> &servers) {
    createServerSocket(servers);
    setupEpoll(servers);
    std::cout << "🔥 WebServ ready - accepting connections!" << std::endl;
    eventLoop(servers);
}

bool Webserv::isServerFd(int fd, std::vector<Server> &servers) {
    for (size_t i = 0; i < servers.size(); i++) {
        const std::vector<int>& fds = servers[i].getServerFd();
        if (std::find(fds.begin(), fds.end(), fd) != fds.end()) {
            return true;
        }
    }
    return false;
}

Server* findServerByServerFd(int fd, std::vector<Server> &servers) {
    for (size_t i = 0; i < servers.size(); i++) {
        const std::vector<int>& server_fds = servers[i].getServerFd();
        if (std::find(server_fds.begin(), server_fds.end(), fd) != server_fds.end()) {
            return &servers[i];
        }
    }
    return NULL;
}

Server* findServerByClientFd(int fd, std::vector<Server> &servers) {
    for (size_t i = 0; i < servers.size(); ++i) {
        if (servers[i].getClientData().count(fd)) {
            return &servers[i];
        }
    }
    return NULL;
}

void Webserv::cleanupClient(Server* server, int client_fd) {
    if (client_fd >= 0) {
        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, client_fd, NULL);
        close(client_fd);
        if (server) {
            server->removeClientData(client_fd);
        }
        std::cout << "🧹 Cleaned up client " << client_fd << std::endl;
    }
}

// *** CORRECTED FUNCTION DEFINITION ***
void Webserv::handleCgiEvent(int fd) {
    if (cgi_jobs.find(fd) == cgi_jobs.end()) return;

    CgiJob& job = cgi_jobs.at(fd);
    char buffer[16384];
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer));

    if (bytes_read > 0) {
        job.output.append(buffer, bytes_read);
    } else { // bytes_read <= 0 means pipe closed or error
        std::cout << "[CGI] Pipe " << fd << " closed. Process " << job.pid << " finished." << std::endl;

        int status;
        waitpid(job.pid, &status, 0); // Reap the child process

        Response response;
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            response = parseCgiOutput(job.output);
        } else {
            int exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
            response = createCgiErrorResponse(exit_code, job.output);
        }

        // Send the response to the original client
        if (job.client_instance) {
            job.client_instance->setResponseToSend(response.toString());
            // Modify epoll to listen for write events for the client
            struct epoll_event event_mod;
            event_mod.events = EPOLLIN | EPOLLOUT | EPOLLET;
            event_mod.data.fd = job.client_fd;
            epoll_ctl(epoll_fd, EPOLL_CTL_MOD, job.client_fd, &event_mod);
        }

        // Cleanup the CGI job
        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
        close(fd);
        cgi_jobs.erase(fd);
    }
}

void Webserv::checkCgiTimeouts() {
    time_t current_time = time(NULL);
    for (std::map<int, CgiJob>::iterator it = cgi_jobs.begin(); it != cgi_jobs.end(); ) {
        if (current_time - it->second.start_time > CGI_TIMEOUT) {
            std::cerr << "[TIMEOUT] CGI script " << it->second.pid << " timed out." << std::endl;
            kill(it->second.pid, SIGKILL);
            waitpid(it->second.pid, NULL, 0); // Reap the killed child

            if (it->second.client_instance) {
                Response err = Response::createErrorResponse(504, "Gateway Timeout");
                it->second.client_instance->setResponseToSend(err.toString());
                struct epoll_event event_mod;
                event_mod.events = EPOLLIN | EPOLLOUT | EPOLLET;
                event_mod.data.fd = it->second.client_fd;
                epoll_ctl(epoll_fd, EPOLL_CTL_MOD, it->second.client_fd, &event_mod);
            }
            
            epoll_ctl(epoll_fd, EPOLL_CTL_DEL, it->first, NULL);
            close(it->first);
            cgi_jobs.erase(it++); // Use post-increment to avoid iterator invalidation
        } else {
            ++it;
        }
    }
}


void Webserv::eventLoop(std::vector<Server> &servers) {
    while (true) {
        int num_events = epoll_wait(epoll_fd, events.data(), MAX_EVENTS, 1000);

        if (num_events == -1) {
            if (errno == EINTR) continue;
            throw std::runtime_error("Error epoll_wait: " + std::string(strerror(errno)));
        }

        checkCgiTimeouts();

        for (int i = 0; i < num_events; i++) {
            int fd = events[i].data.fd;

            if (cgi_jobs.count(fd)) {
                handleCgiEvent(fd); // <-- CORRECTED FUNCTION CALL
            } else if (isServerFd(fd, servers)) {
                Server* server = findServerByServerFd(fd, servers);
                while (true) {
                    int client_fd = accept(fd, NULL, NULL);
                    if (client_fd == -1) break;

                    std::cout << "\n👤 New client connected: fd " << client_fd << std::endl;
                    fcntl(client_fd, F_SETFL, O_NONBLOCK);
                    
                    struct epoll_event event;
                    event.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
                    event.data.fd = client_fd;
                    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event);
                    
                    server->addClient(client_fd, Client(client_fd));
                }
            } else {
                Server* server = findServerByClientFd(fd, servers);
                if (!server) {
                    close(fd);
                    continue;
                }

                Client& client = server->getClientData().at(fd);
                
                if (events[i].events & (EPOLLRDHUP | EPOLLHUP | EPOLLERR)) {
                    cleanupClient(server, fd);
                    continue;
                }

                if (events[i].events & EPOLLIN) {
                    char temp_buffer[16384];
                    ssize_t bytes_read = recv(fd, temp_buffer, sizeof(temp_buffer), 0);

                    if (bytes_read > 0) {
                        client.appendToReadBuffer(temp_buffer, bytes_read);
                        while (client.isHttpRequestComplete()) {
                            if (!client.parseHttpRequest()) {
                                Response err = Response::createErrorResponse(400, "Bad Request");
                                client.setResponseToSend(err.toString());
                            } else {
                                std::cout << "📥 " << client.getMethod() << " " << client.getRequestPath() << " from client " << fd << std::endl;
                                if (isCgiRequest(client, *server)) {
                                    startCgiRequest(client, *server, epoll_fd, cgi_jobs);
                                } else {
                                    Response response;
                                    std::string method = client.getMethod();
                                    if (method == "GET") response = handleGetRequest(client, *server);
                                    else if (method == "POST") response = handlePostRequest(client, *server);
                                    else if (method == "DELETE") response = handleDeleteRequest(client, *server);
                                    else response = Response::createErrorResponse(405, "Method Not Allowed");
                                    client.setResponseToSend(response.toString());
                                }
                            }
                            client.clearProcessedRequest();
                            
                            if (client.hasResponseToSend()) {
                                struct epoll_event event_mod;
                                event_mod.events = EPOLLIN | EPOLLOUT | EPOLLET | EPOLLRDHUP;
                                event_mod.data.fd = fd;
                                epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event_mod);
                            }
                        }
                    } else if (bytes_read == 0) {
                        cleanupClient(server, fd);
                    }
                }

                if (events[i].events & EPOLLOUT) {
                    if (client.hasResponseToSend()) {
                        if (client.sendPendingResponse(fd)) {
                            std::cout << "📤 Response sent to client " << fd << std::endl;
                            client.clearSentResponse();
                            struct epoll_event event_mod;
                            event_mod.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
                            event_mod.data.fd = fd;
                            epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event_mod);
                        }
                    }
                }
            }
        }
    }
}

void Webserv::setupEpoll(std::vector<Server> &servers) {
	try {
		epoll_fd = epoll_create1(0);
		if (epoll_fd < 0) throw std::runtime_error("epoll_create1 failed");

		for (size_t i = 0; i < servers.size(); ++i) {
			const std::vector<int>& server_fds = servers[i].getServerFd();
			for (size_t j = 0; j < server_fds.size(); ++j) {
				struct epoll_event event = {};
				event.events = EPOLLIN;
				event.data.fd = server_fds[j];
				if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fds[j], &event) < 0) {
					throw std::runtime_error("epoll_ctl failed for server fd");
				}
				std::cout << "Server[" << i << "]: Successfully added server_fd " << server_fds[j] << " to Epoll." << std::endl;
			}
		}
		std::cout << "Epoll setup complete." << std::endl;
	} catch (const std::exception &e) {
		std::cerr << "Epoll setup failed: " << e.what() << std::endl;
		if (epoll_fd >= 0) close(epoll_fd);
		exit(EXIT_FAILURE);
	}
}

void Webserv::createServerSocket(std::vector<Server> &servers) {
	try {
		for (size_t i = 0; i < servers.size(); ++i) {
			std::set<int> listen_ports = servers[i].getListenPorts();
			for (std::set<int>::iterator it = listen_ports.begin(); it != listen_ports.end(); ++it) {
				int server_fd = socket(AF_INET, SOCK_STREAM, 0);
				if (server_fd < 0) throw std::runtime_error("socket failed");

				int opt = 1;
				if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
					close(server_fd);
					throw std::runtime_error("setsockopt failed");
				}

				if (fcntl(server_fd, F_SETFL, O_NONBLOCK) < 0) {
					close(server_fd);
					throw std::runtime_error("fcntl failed");
				}
				
				struct sockaddr_in server_addr = {};
				server_addr.sin_family = AF_INET;
				server_addr.sin_addr.s_addr = INADDR_ANY;
				server_addr.sin_port = htons(*it);

				if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
					close(server_fd);
					throw std::runtime_error("bind failed on port " + intToString(*it));
				}

				if (listen(server_fd, SOMAXCONN) < 0) {
					close(server_fd);
					throw std::runtime_error("listen failed");
				}

				servers[i].addServerFd(server_fd);
				std::cout << "Server listening on port: " << *it << " with fd: " << server_fd << std::endl;
			}
		}
	} catch (const std::exception &e) {
		std::cerr << "Server setup failed: " << e.what() << std::endl;
		exitCloseAllServerFds(servers);
		exit(EXIT_FAILURE);
	}
}