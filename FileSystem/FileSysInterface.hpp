#ifndef FILESYSINTERFACE_HPP
#define FILESYSINTERFACE_HPP

#include "FileSystem.hpp"

// This function is supposed to be the single interface of this component. Through this the event loop
// can request anything from the FileSystem and obtain statuses, type of content and the actual body if the response
FileResult	handleFileRequest(const LocationConfig& loc, 
							const std::string& method, 
							const std::string& uri,
							const std::string& path,
							const std::string& query,
							const std::string& body); //empty for GET and DELETE

#endif