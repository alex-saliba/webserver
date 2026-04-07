# Webserv - Project 42 Belgium

## 1. WHAT IS A WEB SERVER?

**Simple definition:** A program that listens on a port and responds to web page requests.

**Famous examples:** Apache, Nginx

**Project mission:** To recreate with a team of 2 teammates a mini-Apache/Nginx in C++.

**Basic principle:**
- Listen on a port (e.g., 8080)
- Receive HTTP requests ("give me index.html")
- Search for the requested file
- Return the file or an error (404)

---

## 2. THE HTTP PROTOCOL

### Structure of an HTTP Request:
```http
GET /index.html HTTP/1.1    ← Request line (method, path, version)
Host: localhost:8080        ← Headers (additional info)
Accept: text/html           
User-Agent: Mozilla/5.0...
                            ← Empty line (end of headers)
[optional body]             ← Request body (for POST)

```

###  Structure of an HTTP Response:
```http
HTTP/1.1 200 OK             ← Status line (version, code, message)
Content-Type: text/html     ← Response headers
Content-Length: 52
Date: Mon, 23 Jun 2025...
                            ← Empty line
<html>Hello World!</html>   ← Response body
```

### Main HTTP Methods:
- GET: "Give me something" (files, pages)
- POST: "Here is some data, process it" (forms, uploads)
- DELETE: "Delete this" (deleting files)

### Common Status Codes:
- 200 OK: Everything is fine
- 404 Not Found: File not found
- 500 Internal Server Error: Server error
- 301/302: Redirection

## 3. ESSENTIAL NETWORKING CONCEPTS
### Socket
**Analogy:** A telephone jack for the internet.

- **Server socket:** Like a company switchboard. Listens on a port (e.g., 8080) and waits for clients to connect.

- **Client socket:** Like a personal phone. Connects to the server and exchanges data (requests/responses).

### epoll
**Problem:** How to handle 1000+ simultaneous clients?
**Solution:** epoll acts as a supervisor watching thousands of sockets.

- **Performance:** Handles 10,000+ simultaneous connections efficiently.

- **Efficiency:** Only wakes up when there is active work to do.

- Scalability: Adding clients does not slow the system down.

### Non-blocking I/O
**Principle:** No function ever "blocks" the main thread.

- **accept()** returns immediately even if no one connects.

- **recv()** returns immediately even if there is no data.
**Result:** The server always remains responsive.

### Edge-triggered vs. Level-triggered
- **Level-triggered:** "There is data to read" (simple mode).
- **Edge-triggered:** "New data has just arrived" (performance mode).

## 4. WEBSERV PROJECT ARCHITECTURE
### General Organization:
```
main.cpp → Parse config → Launch Webserv → Infinite epoll loop
```

### Main Classes:
### ConfigParser: Transforms the .conf text file into C++ objects.

```Nginx
server {                    → Server Object
    listen 8080;           → _listen_ports.insert(8080)
    server_name localhost; → _server_names.push_back("localhost")
    location / {           → Location Object with _path = "/"
        methods GET POST;  → _methods = {"GET", "POST"}
        root /var/www;     → _root = "/var/www"
        index index.html;  → _index_files = {"index.html"}
    }
}
```

### Server: A virtual server representation.
- Listening ports
- Server names
- Error pages
- Locations/routes

### Location: Rules for a specific path.
- Allowed methods (GET, POST...)
- Root folder
- Index files
- CGI configuration
- Upload logic

### Webserv: The core network engine.
- Socket management
- epoll configuration
- Event loop execution

### Client: Represents an active connection.
- Read buffer
- HTTP request parsing
- Connection state management

## 5. COMPLETE REQUEST FLOW
1. Browser requests: ```http://localhost:8080/index.html```
2. TCP connection → ```accept()``` creates a ```client_fd```.
3. ```epoll``` detects data available to read on ```client_fd```.

4. ```recv()``` reads the raw HTTP request string.

5. **HTTP Parsing:** Extracts method (```GET```), path (```/index.html```), and headers.

6. **Configuration matching:** Finds the correct Server (port 8080) and Location (path="/") based on the parsed data.

7. **Request processing:** Verifies permissions, builds the absolute path (/var/www/index.html), and reads the file.

8. **Response generation:** Assembles the status line, headers, and body content.

9. ```send()``` transmits the generated HTTP response back to the client.

10. The client's browser receives and displays the page.

## 6. FEATURES IMPLEMENTED
### Configuration Parser:
- Reads ```.conf``` files (Nginx syntax).
- Validates syntax (ports, paths, methods).
- Handles size directives (e.g., 10m, 1g).
- Outputs clear error messages with line numbers.

### Network Server:
- Socket creation and binding for each configured port.
- epoll configuration using edge-triggered mode.
- Non-blocking I/O for multiple connection management.

### HTTP Parsing:
- Request line and header analysis.
- Support for Content-Length and Transfer-Encoding: chunked.
- Mandatory headers validation.
- Handling of partial and fragmented requests.

### Architecture:
- Well-organized and strictly separated classes.
- Robust error and exception handling.

## 7. IMPORTANT TECHNICAL DETAILS
### Edge-triggered ```epoll```:
- Offers better performance than level-triggered.
- Requires reading ALL available data on every event trigger (utilizing ```while(true)``` loops for ```accept()``` and ```recv()```).

### State Management:
- Each client maintains its own isolated buffer.
- Accounts for requests arriving in unpredictable chunks.
- Utilizes state-checking functions (e.g., ```isHttpRequestComplete()```) before processing.

### Robust Validation:
- Ports restricted between 1-65535.
- URI paths strictly enforced to start with ```/```.
- Malformed HTTP header rejection.

### Smart Matching Logic:
- Routing favors the most specific match. For example, a request to ```/images/cat.jpg``` will match ```location /images/``` over ```location /```.

### Performance Optimizations:
- A single thread efficiently manages thousands of concurrent clients.
- Prevents dynamic memory allocation inside the main event loop.
- Client buffers are reused to minimize overhead.

## 8. RESOURCES AND TESTING TOOLS
### HTTP Standards:
- RFC 7230-7235 (HTTP/1.1)
- MDN Web Docs (HTTP headers, status codes)

### System Documentation (Linux):
- ```man epoll```
- ```man socket```
- ```man fcntl```

### Useful Testing Commands:
```Bash
# Test a simple GET request
curl -v http://localhost:8080/

# View response headers only
curl -I http://localhost:8080/index.html

# Test a POST request with payload
curl -X POST -d "data=test" http://localhost:8080/upload

# Benchmark / Stress test
ab -n 1000 -c 10 http://localhost:8080/
```
