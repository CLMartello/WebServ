#include "../includes/Token.hpp"

static bool isBlank(char c)
{
	return (c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f');
}

static bool isSpecial(char c)
{
	return (c == '{' || c == '}' || c == ';');
}

std::vector<Token> tokenize(const std::string& content)
{
	std::vector<Token>	tokens;
	tokens.reserve(content.size() / 6);
	int	line = 1;
	size_t	i = 0;

	while (i < content.size())
	{
		char c = content[i];

		if (c == '\n') //newline
		{
			line++;
			i++;
		}
		else if (isBlank(c)) //other white spaces. Keep going
			i++;
		else if (c == '#') //comment. Keep going until a newline is found OR we get to the end of the string
		{
			while (i < content.size() && content[i] != '\n')
				i++;
		}
		else if (isSpecial(c)) //special characters are tokens themselves. Add them to the vector and move on
		{
			Token t;
			t.text = std::string(1, c);
			t.line = line;
			tokens.push_back(t);
			i++;
		}
		else //we found a word
		{
			size_t start = i;
			while (i < content.size() && !isBlank(content[i]) &&
			!isSpecial(content[i]) && content[i] != '\n' && content[i] != '#')
				i++;
			Token t;
			t.text = content.substr(start, i - start);
			t.line = line;
			tokens.push_back(t);
		}
	}
	return tokens;
}

std::string readFile(const std::string& path)
{
	struct stat st;
	if (stat(path.c_str(), &st) != 0)
		throw std::runtime_error("Cannot open file <" + path +  ">"); //check the OS for permissions
	if (!S_ISREG(st.st_mode))
		throw std::runtime_error("<" + path + "> is not a regular file");

	std::ifstream file(path.c_str());
	if (!file.is_open())
		throw std::runtime_error("cannot open file <" + path + ">"); //check for the success of the operation
	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}