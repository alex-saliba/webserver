// #ifndef CLIENT_HPP
// #define CLIENT_HPP

// #include <string>
// #include <iostream>
// #include <map>
// #include <sstream>
// // #include <algorithm>
// #include <cctype>   // used for toLower(), isdigit()
// #include <set>
// #include <cstdlib>  // for strtoul
// #include <vector>

// // #define MAX_BUFFER_SIZE 8192

// #define MAX_HEADER_SIZE 8192     // 8KB
// #define MAX_BODY_SIZE 1048576    // 1MB
// #define MAX_TOTAL_REQUEST_SIZE (MAX_HEADER_SIZE + MAX_BODY_SIZE)

// class Client {

//     private:
    
//     int client_fd;
//     std::string read_buffer;
//         // std::string header_buffer; use these instead of one large buffer.
//         // std::string body_buffer;
        
//         std::string write_buffer;
//         // size_t  total_bytes_received;
        
//         // Error state members
//         bool            invalid_http_request; // Flag to indicate an error occurred.
//         int             http_error_status_code; // Stores the status code (e.g., 400, 413, 501).
//         std::string     http_status_message; // Stores the reason phrase (e.g., "Bad Request", "Payload Too Large").
        
//         // FOR PARSING
//         // HTTP Request Line
//         std::string request_line; // The first line of the HTTP request, e.g., "GET /index.html HTTP/1.1"
        
//         std::string method;       // e.g., "GET", "POST", "PUT", "DELETE", "HEAD"
//         std::string request_path; // e.g., "/index.html"
//         std::string http_version; // e.g., "HTTP/1.0" or "HTTP/1.1"
        
//         // Headers
//         std::string headers;
//         std::multimap<std::string, std::string> raw_headers; // intermediate storage for raw headers
//         std::multimap<std::string, std::string> parsed_headers; // contains final headers
//         // std::map<std::string, std::string> parsed_headers; // used for e.g. parsed_headers["content-length"] == "123"
        
//         // Type of request body to parse
//         bool    is_content_length_request;
//         bool    is_transfer_encoding_request;
        
//         size_t  content_length;

// 		size_t expected_content_length;
//         std::string host;
        
//         // Body
//         std::string body;
        
//         // For request state tracking
//         bool headers_parsed;
//         bool request_complete;
        
//         // Optional: timestamp for timeouts
//         // Optional: parsed HTTP request object
        

// 		// Variables pour gérer les réponses (à ajouter dans private aussi)
// 		std::string response_to_send;    // La réponse HTTP complète à envoyer
//     	size_t bytes_sent;               // Combien de bytes ont été envoyés
//     	bool response_ready;             // Est-ce qu'on a une réponse prête ?
        
//         public:
//             Client(); // constructor
//             Client(int client_fd); //int constructor
//             ~Client(); // destructor
            
            
//             // getters
//             std::string &getReadBuffer();
//             // size_t &getTotalBytesReceived();
            
//             void appendToReadBuffer(const char *data, size_t len);
//             bool isBufferTooLarge() const;
//             size_t getContentLength(const std::string &headers) const;
//             bool isHttpRequestComplete() const;
//             bool isContentLengthRequestComplete(size_t headers_end, const std::string &headers) const;
//             bool isChunkedRequestComplete(size_t pos) const;

//             // PARSING METHODS
//             // Request line parsing
//             bool parseHttpRequest();
//             bool extractRequestLine();
//             bool parseRequestLine();
//             bool checkRequestMethod();
//             bool checkRequestPath();
//             bool checkHttpVersion();

//             // Header parsing
//             bool parseHeaders();
//             bool extractHeadersString();
//             bool parseHeadersString();
//             bool checkRequiredHeadersExist();
//             bool checkRequiredHeadersValuesValid();
//             bool buildNormalizedHeadersMap();
//             bool isHostValueValid();
//             bool isContentLengthValueValid();
//             bool isTransferEncodingValueValid();

//             // Body parsing
//             bool parseBody();
//             bool extractBodyString();


// 			// Getters pour accéder aux données parsées de la requête HTTP
// 			const std::string& getMethod() const;
// 			const std::string& getRequestPath() const;
// 			const std::string& getHttpVersion() const;
// 			const std::string& getHost() const;
// 			const std::string& getBody() const;

// 			// Getters pour l'état de la requête
// 			bool hasInvalidRequest() const;
// 			int getErrorStatusCode() const;
// 			const std::string& getErrorMessage() const;

// 			// Méthodes pour gérer l'envoi des réponses
// 			void setResponseToSend(const std::string& response);
// 			bool hasResponseToSend() const;
// 			bool isResponseFullySent() const;
// 			bool sendPendingResponse(int fd);  // Retourne true si tout est envoyé
// 			void clearSentResponse();          // Reset pour la prochaine requête



// 			// moi
// 			const std::string& getContentType() const;


// 			void clearProcessedRequest();
// 			size_t calculateRequestSize() const;
// 			bool isContentLengthRequest() const;
// 			bool isTransferEncodingRequest() const;
// 			size_t getContentLength() const;
// };

// #endif

#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <iostream>
#include <map>
#include <sstream>
#include <cctype>
#include <set>
#include <cstdlib>
#include <vector>

#define MAX_HEADER_SIZE 8192
#define MAX_BODY_SIZE 1048576
#define MAX_TOTAL_REQUEST_SIZE (MAX_HEADER_SIZE + MAX_BODY_SIZE)

class Client {

    private:
    
    int client_fd;
    std::string read_buffer;
        
    std::string write_buffer;
    
    // Error state members
    bool            invalid_http_request;
    int             http_error_status_code;
    std::string     http_status_message;
    
    // FOR PARSING
    // HTTP Request Line
    std::string request_line;
    
    std::string method;
    std::string request_path;
    std::string http_version;
    
    // Headers
    std::string headers;
    std::multimap<std::string, std::string> raw_headers;
    std::multimap<std::string, std::string> parsed_headers;
    
    // Type of request body to parse
    bool    is_content_length_request;
    bool    is_transfer_encoding_request;
    
    size_t  content_length;

    size_t expected_content_length;
    std::string host;
    
    // Body
    std::string body;
    
    // For request state tracking
    bool headers_parsed;
    bool request_complete;
    
    // Variables for handling responses
    std::string response_to_send;
    size_t bytes_sent;
    bool response_ready;
    
    public:
        Client();
        Client(int client_fd);
        ~Client();
        
        // Getters
        int getClientFd() const; // <-- ADDED THIS LINE
        std::string &getReadBuffer();
        
        void appendToReadBuffer(const char *data, size_t len);
        bool isBufferTooLarge() const;
        size_t getContentLength(const std::string &headers) const;
        bool isHttpRequestComplete() const;
        bool isContentLengthRequestComplete(size_t headers_end, const std::string &headers) const;
        bool isChunkedRequestComplete(size_t pos) const;

        // PARSING METHODS
        bool parseHttpRequest();
        bool extractRequestLine();
        bool parseRequestLine();
        bool checkRequestMethod();
        bool checkRequestPath();
        bool checkHttpVersion();

        // Header parsing
        bool parseHeaders();
        bool extractHeadersString();
        bool parseHeadersString();
        bool checkRequiredHeadersExist();
        bool checkRequiredHeadersValuesValid();
        bool buildNormalizedHeadersMap();
        bool isHostValueValid();
        bool isContentLengthValueValid();
        bool isTransferEncodingValueValid();

        // Body parsing
        bool parseBody();
        bool extractBodyString();

        // Getters for parsed HTTP request data
        const std::string& getMethod() const;
        const std::string& getRequestPath() const;
        const std::string& getHttpVersion() const;
        const std::string& getHost() const;
        const std::string& getBody() const;

        // Getters for request state
        bool hasInvalidRequest() const;
        int getErrorStatusCode() const;
        const std::string& getErrorMessage() const;

        // Methods for handling response sending
        void setResponseToSend(const std::string& response);
        bool hasResponseToSend() const;
        bool isResponseFullySent() const;
        bool sendPendingResponse(int fd);
        void clearSentResponse();

        const std::string& getContentType() const;
        void clearProcessedRequest();
        size_t calculateRequestSize() const;
        bool isContentLengthRequest() const;
        bool isTransferEncodingRequest() const;
        size_t getContentLength() const;
};

#endif