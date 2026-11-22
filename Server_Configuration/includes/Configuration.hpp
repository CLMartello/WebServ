#ifndef CONFIGURATION_HPP
#define CONFIGURATION_HPP

#include "ParserConfig.hpp"
#include <sys/stat.h>
#include <unistd.h>

// This is the only external function that needs to be called from outside the component, from main
// config_file is argv[1]
// function will raise an exception in case any phase of the parsing goes wrong, therefore it must be called
// within a try/catch block
std::vector<ServerConfig>	getAllServers(const std::string& config_file);

#endif