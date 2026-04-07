#ifndef LOCATION_HPP
#define LOCATION_HPP

#include <string>
#include <vector>
#include <set>
#include <limits>
#include <map>


#ifndef SIZE_MAX
#define SIZE_MAX ((size_t)-1)
#endif
const size_t LOCATION_MAX_BODY_SIZE_UNSET = SIZE_MAX;


class Location {
private:
    std::string _path;
    std::set<std::string> _methods;
    std::string _root;
    bool _autoindex;
    std::vector<std::string> _index_files;
	std::map<std::string, std::string> _cgi_configs;
    bool _upload_enable;
    std::string _upload_store;
    int _return_code;
    std::string _return_url;
    size_t _client_max_body_size;

    static bool isValidHttpMethod(const std::string& method);
    static bool isValidRedirectCode(int code);

public:
    Location();
    ~Location();

    // Setters
    void setPath(const std::string& path);
    void addMethod(const std::string& method);
    void setRoot(const std::string& root);
    void setAutoindex(bool autoindex);
    void addIndexFile(const std::string& index_file);
    // void setCgiExtension(const std::string& extension);
    // void setCgiPath(const std::string& path);
    void setUploadEnable(bool enable);
    void setUploadStore(const std::string& store);
    void setReturn(int code, const std::string& url);
    void setClientMaxBodySize(size_t size);

    // Getters
    const std::string& getPath() const;
    const std::set<std::string>& getMethods() const;
    const std::string& getRoot() const;
    bool getAutoindex() const;
    const std::vector<std::string>& getIndexFiles() const;
    // const std::string& getCgiExtension() const;
    // const std::string& getCgiPath() const;
    bool isUploadEnabled() const;
    const std::string& getUploadStore() const;
    int getReturnCode() const;
    const std::string& getReturnUrl() const;
    size_t getClientMaxBodySize() const;


    bool isMethodAllowed(const std::string& method) const;
	void addCgiConfig(const std::string& extension, const std::string& interpreter);
	bool hasCgiFor(const std::string& extension) const;
	std::string getCgiInterpreter(const std::string& extension) const;
	std::vector<std::string> getSupportedCgiExtensions() const;
	std::string getCgiExtension() const;
	std::string getCgiPath() const;
};

#endif