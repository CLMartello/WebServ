# Server_Configuration User Guide

This file contains orientations regarding the usage of the Server_Configuration component.

## Why this file

As components can get confusing, and adhering to the philosohy of OOP (obfuscation and isolation of inner mechanisms) and Component Based Development, this guide aims to make the incorporation of this component and its features as easy and direct as possible.

## What is this component

As defined in the early stages of project development, this server is divided in five components, each one of which should be able to behave almost as an Object on itself: presenting an interface through which other components can use it and interact with it.

Server_Configuration is the first line once our program starts running: it takes on the configuration file passed as argument to the executable binary and instantiates as many servers as the file requires, granted the given configurations are valid.

## Usage Constraints

The <getAllServers(const std::string& config_file)> function throws std::runtime_error exceptions, for which reason the function that calls it must do so inside a <try> block.

User must also keep in mind the following constraints:
- A single server can have several interfaces, making it necessary to loop over <getInterfaces()> for each server;
- One socket is supported per unique <host:port> pair, regardless of wether several servers share it;
- Default server is the first server declared for that <host:port> pair;
- A socket on <0.0.0.0:8080> receives connections for any local IP, so matching by port alone may be needed;
- <getName()> can be empty, meaning no name.

## Component Interfaces

In order to use this component, all that is required is present in "Server_Configuration/includes/Configuration.hpp". This header file contains the sum of all the includes the component possesses, avoiding verbose inclusions. It also contains a single function
```
std::vector<ServerConfig>	getAllServers(const std::string& config_file);
```
This function receives as its sole argument a pointer to a string, namely the path to the configuration file relative to the binary (i.e. argv[1]).

If more granular interfaces are required, either for working with individual servers or individual locations inside each server, those can be found in the following headers, in the form of either standard getters or helper functions:

- ServerConfig.hpp;
- LocationConfig.hpp;

### Server Interfaces

Each server consists of an object of this class. The attributes of this class, which can be accessed via getter functions, are as follow:
- root;
- name (which can be empty);
- max body size;
- error pages;
- locations (more on that later)
- interfaces, consisting each of the following:
	- host;
	- port

The getter functions for this class are:
```
const std::vector<_interfaceStruct>&	getInterfaces()const;
const std::string&						getRoot()const;
const std::string&						getName()const;
size_t									getMaxBodySize()const;
const std::map<int, std::string>&		getErrorPages()const;
const std::vector<LocationConfig>&		getLocations()const;
```

Some useful helper functions can be found as well
```
const LocationConfig*	findLocation(const std::string& uri)const;
std::string				getRootFor(const LocationConfig& location)const;
```

### Location Interfaces

As stated above, each server can have several locations, for all kinds of different purposes. Those locations are represented in code through the LocationConfig class.

Each location contains the following attributes:
- path;
- root;
- methods;
- index;
- autoIndex;
- uploadDir;
- redirectCode;
- redirectTarget;
- cgi

Like with ServerConfig, also LocationConfig has several helper and getter functions

Getters are as follow
```
const std::string&							getPath()const;
const std::string&							getRoot()const;
const std::vector<std::string>&				getMethods()const;
const std::vector<std::string>&				getIndex()const;
bool										hasAutoIndex()const; //default is FALSE.
const std::string&							getUploadDir()const;
int											getRedirectCode()const; //default is ZERO. I.e. if this is zero we have no error codes
const std::string&							getRedirectTarget()const;
const std::map<std::string, std::string>&	getCgi()const;
```

**keep in mind the following**: default value for hasAutoIndex is FALSE (i.e. location has no auto index unless configuration file states oherwise). Also default value for getRedirectCode is 0 (i.e. if this function returns 0, it means no error code was configured for this specific location).

Helper functions that might be useful:
```
bool	isMethodAllowed(const std::string& method)const;
bool	hasRoot()const;
```

# Configuration Errors

The parser was done in such fashion that a log with the configuration error and the line in which it was encountered are displayed in the terminal. Those errors are thrown as <std::runtime_error>, which must be cought at the main function, or at the function that called <getAllServers(const std::string& config_file)>.

