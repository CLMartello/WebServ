#ifndef Token_HPP
#define Token_HPP

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <sys/stat.h>

struct Token
{
	std::string	text;
	int			line;
};

// Functions

std::vector<Token> tokenize(const std::string& content);
std::string readFile(const std::string& path);

#endif