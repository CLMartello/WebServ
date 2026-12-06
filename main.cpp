#include <vector>
#include "Server_Configuration/includes/Configuration.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/EventLoop.hpp"
#include "FileSystem/FileSysInterface.hpp"

int	main()
{
	// Parsing ade
	std::vector<ServerConfig>	Servers;

		// Server 1
		ServerConfig conf1 = ServerConfig();
		conf1.setName("Server 1");
		conf1.addInterface("0.0.0.0", 6500);
		conf1.addInterface("0.0.0.0", 6501);
		conf1.addInterface("0.0.0.0", 6502);
		Servers.push_back(conf1);

		// Server 2
		ServerConfig conf2 = ServerConfig();
		conf2.setName("Server 2");
		conf2.addInterface("0.0.0.0", 7500);
		Servers.push_back(conf2);

	// Network socket, puertos and ip for all servers
	NetworkManage Network = NetworkManage(Servers);
	Network.initialize();

	// Elevenlopp acept and response
	ElentLoop event = ElentLoop(Servers, Network);
	//event.acceptSequential();
	event.acceptPoll();
}

// int main(int argc, char** argv)
// {
// 	if (argc != 2)
// 	{
// 		std::cerr << "\033[1;31mError:\033[0m Usage: ./WebServer config_files/<configuration_file>" << std::endl;
// 		return 1;
// 	}

// 	std::vector<ServerConfig> Servers;

// 	try
// 	{
// 		Servers = getAllServers(argv[1]);

// 	// 	std::cout << "\n***** Testing buildPath() ************\n" << std::endl;{
// 	// 	const std::string uri[7] = {"www/index.html",
// 	// 							"/my%20file.txt",
// 	// 							"/page?x=1",
// 	// 							"/../../etc/passwd",
// 	// 							"/%2e%2e/secret",
// 	// 							"/a%zz",
// 	// 							"/file%00.txt"};

// 	// 	for (size_t i = 0; i < Servers.size(); i++)
// 	// 	{
// 	// 		const LocationConfig* Loc;
// 	// 		std::string path;
// 	// 		std::string query;
// 	// 		for (size_t j = 0; j < 7; j++){
// 	// 			Loc = Servers[i].findLocation(uri[j]);
// 	// 			if (!Loc)
// 	// 				continue;
// 	// 			std::cout << "URI [" << uri[j] << "]\n\t";
// 	// 			if (buildPath(Servers[i], *Loc, uri[j], path, query))
// 	// 				std::cout << "Path: " << path << "\n\tQuery: " << query << std::endl;
// 	// 			else
// 	// 				std::cout << "\033[1;31mREJECTED\033[0m" << std::endl;
// 	// 		}
// 	// 	}
// 	// }

// 	// 	std::cout << "\n***** Testing getPathType() ************\n" << std::endl;{
// 	// 	const std::string pathTypeTest[] = {"www/index.html",
// 	// 									"www",
// 	// 									"www/nope.html",
// 	// 									"www.index.html/foo",
// 	// 									"/dev/null",
// 	// 									"ade_test.txt"};

// 	// 	std::string pathenum[] = {"PATH_NOT_FOUND", "PATH_FORBIDDEN", "PATH_FILE", "PATH_DIRECTORY", "PATH_OTHER"};
// 	// 	for (size_t i = 0; i < (sizeof(pathTypeTest)/sizeof(pathTypeTest[0])); i++)
// 	// 	{
// 	// 		PathType res = getPathType(pathTypeTest[i]);
// 	// 		for (size_t j = 0; j < 5; j++)
// 	// 		{
// 	// 			if (res == j)
// 	// 				std::cout << pathTypeTest[i] << ": " << pathenum[res] << std::endl;
// 	// 		}
// 	// 	}
// 	// }

// 	// 	std::cout << "\n***** Testing getContentType() ************\n" << std::endl;{
// 	// 	const std::string contentTypeTest[] = {"index.html",
// 	// 									"photo.PNG",
// 	// 									"archive.tar.gz",
// 	// 									"Makefile",
// 	// 									".hidden",
// 	// 									"www.old/Makefile"};

// 	// 	for (size_t i = 0; i < (sizeof(contentTypeTest)/sizeof(contentTypeTest[0])); i++)
// 	// 		std::cout << "Content type for [" << contentTypeTest[i] << "]: " << getContentType(contentTypeTest[i]) << std::endl;
// 	// }

// 	// 	std::cout << "\n***** Testing serveFile() ************\n" << std::endl;{

// 	// 	{const std::string path = "www/index.html";
// 	// 	FileResult myfile = serveFile(path);
// 	// 	std::cout << "Tested Path: " << path << std::endl;
// 	// 	std::cout << "status: " << myfile.status << std::endl;
// 	// 	std::cout << "body: " << myfile.body << std::endl;
// 	// 	std::cout << "contentType: " << myfile.contentType << std::endl;}

// 	// 	{const std::string path = "www/images/download.jpeg";
// 	// 	FileResult myfile = serveFile(path);
// 	// 	std::cout << "\n\nTested Path: " << path << std::endl;
// 	// 	std::cout << "status: " << myfile.status << std::endl;
// 	// 	std::cout << "byte count for file body: " << myfile.body.size() << " \033[1;33m(Test this byte count against the atual file size with ls -l)\033[0m" << std::endl;
// 	// 	std::cout << "contentType: " << myfile.contentType << std::endl;}
// 	// }

// 	// 	std::cout << "\n***** Testing serveDirectory() ************\n" << std::endl;{
// 	// 	struct Case {const char* locPath; const char* folder;};
// 	// 	Case cases[] = {
// 	// 		{"/", "www"},
// 	// 		{"/", "www/html"},
// 	// 		{"/uploads", "www/uploads"},
// 	// 		{"/images", "www/images"},
// 	// 		{"/testdir", "www/testdir"}
// 	// 	};

// 	// 	ServerConfig& server = Servers[0];
// 	// 	for (size_t i = 0; i < (sizeof(cases)/sizeof(cases[0])); i++)
// 	// 	{
// 	// 		const LocationConfig* loc = server.findLocation(cases[i].locPath);
// 	// 		if (!loc)
// 	// 		{
// 	// 			std::cout << "No location " << cases[i].locPath << std::endl;
// 	// 			continue;
// 	// 		}
// 	// 		FileResult res = serveDirectory(cases[i].folder, "", *loc);
// 	// 		std::cout << "location " << cases[i].locPath
// 	// 				<< ", folder " << cases[i].folder
// 	// 				<< "-> status " << res.status
// 	// 				<< ", type[" << res.contentType << "]"
// 	// 				<< ", body " << res.body.size() << " bytes" << std::endl;
// 	// 	}
// 	// }

// 	// std::cout << "\n***** Testing serveDirectory() ************\n" << std::endl;{
// 	// 	(void)Servers;
// 	// 	LocationConfig loc;
// 	// 	loc.setAutoIndex(true);
// 	// 	FileResult res = serveDirectory("www/test", "/test/", loc);
// 	// 	std::cout << "status: " << res.status << std::endl;
// 	// 	std::cout << res.body << std::endl;
// 	// }

// 	// std::cout << "\n***** Testing deleteFile() ************\n" << std::endl;{
// 	// 	(void)Servers;
// 	// 	FileResult res = deleteFile("www/test/a.txt");
// 	// 	std::cout << "Status: " << res.status << std::endl;
// 	// }

// 	// std::cout << "\n***** Testing handleFileRequest() ************\n" << std::endl;{
// 	// 	struct Request{
// 	// 		const char* method;
// 	// 		const char* uri;
// 	// 		int expected;
// 	// 	};
// 	// 	Request requests [] = {
// 	// 		{"GET", "/index.html", 200},
// 	// 		{"GET", "/nope", 404},
// 	// 		{"POST", "/", 405},
// 	// 		{"GET", "/old-page", 301},
// 	// 		{"DELETE", "/test/a&b.txt", 204},
// 	// 		{"GET", "/../main.cpp", 400},
// 	// 		{"DELETE", "/uploads", 403},
// 	// 		{"GET", "/html", 301},
// 	// 		{"GET", "/html/", 200},
// 	// 		{"GET", "/uploads", 301}
// 	// 	};

// 	// 	for (size_t i = 0; i < (sizeof(requests)/sizeof(requests[0])); i++)
// 	// 	{
// 	// 		FileResult res = handleFileRequest(Servers[0], requests[i].method, requests[i].uri);
// 	// 		std::cout << "Request: " << requests[i].method << " " << requests[i].uri << "->" << res.status
// 	// 		<< (res.status == requests[i].expected ? " OK " : " EXPECTED ")
// 	// 		<< (res.status == requests[i].expected ? 0 : requests[i].expected) 
// 	// 		<< " LOCATION: " << res.location
// 	// 		<< std::endl;
// 	// 		std::cout << std::endl;
// 	// 	}
// 	// }

// 	// std::cout << "\n***** Testing uploadFile() ************\n" << std::endl;{
// 	// 	LocationConfig loc;
// 	// 	loc.setUploadDir("www/uploads");
// 	// 	LocationConfig no_up;

// 	// 	struct Request
// 	// 	{
// 	// 		const std::string name;
// 	// 		const std::string body;
// 	// 		int expected_status;
// 	// 	};

// 	// 	Request requests [] = {
// 	// 		{"a.txt", "hello", 201},
// 	// 		{"../x", "hi", 400},
// 	// 		{"", "hi there", 400},
// 	// 		{"just_bytes.txt", "\xff\'", 201}
// 	// 	};

// 	// 	std::remove("www/uploads/a.txt");
// 	// 	std::remove("www/uploads/just_bytes.txt");
// 	// 	std::cout << "***Location HAS upload dir***" << std::endl;
// 	// 	for (size_t i = 0; i < (sizeof(requests)/sizeof(requests[0])); i++)
// 	// 	{
// 	// 		FileResult res = uploadFile(loc, requests[i].name, requests[i].body);
// 	// 		std::cout << "Request: "
// 	// 		<< requests[i].name << " : "
// 	// 		<< requests[i].body << " : "
// 	// 		<< requests[i].expected_status << " -> "
// 	// 		<< (res.status == requests[i].expected_status ? " OK " : " FAIL ")
// 	// 		<< (res.status == requests[i].expected_status ? 0 : res.status)
// 	// 		<< std::endl;
// 	// 		if (i == 0)
// 	// 		{
// 	// 			res = uploadFile(loc, requests[i].name, requests[i].body);
// 	// 			std::cout << "Request: "
// 	// 			<< requests[i].name << " : "
// 	// 			<< requests[i].body << " : "
// 	// 			<< requests[i].expected_status << " -> "
// 	// 			<< (res.status == requests[i].expected_status ? " OK " : " FAIL ")
// 	// 			<< (res.status == requests[i].expected_status ? 0 : res.status)
// 	// 			<< std::endl;
// 	// 		}
// 	// 	}

// 	// 	std::cout << "***Location DOES NOT HAVE upload dir***" << std::endl;
// 	// 	for (size_t i = 0; i < (sizeof(requests)/sizeof(requests[0])); i++)
// 	// 	{
// 	// 		FileResult res = uploadFile(no_up, requests[i].name, requests[i].body);
// 	// 		std::cout << "Request: "
// 	// 		<< requests[i].name << " : "
// 	// 		<< requests[i].body << " : "
// 	// 		<< requests[i].expected_status << " -> "
// 	// 		<< (res.status == requests[i].expected_status ? " OK " : " FAIL ")
// 	// 		<< (res.status == requests[i].expected_status ? 0 : res.status)
// 	// 		<< std::endl;
// 	// 	}

// 	// 	{
// 	// 		std::remove("www/uploads.Xtreme_test");
// 	// 		const std::string body("\xff\x27\x00\x41", 4);
// 	// 		FileResult res = uploadFile(loc, "Xtreme_test", body);
// 	// 		std::cout << res.status << std::endl;
// 	// 	}
// 	// }

// 	// std::cout << "\n***** Testing uploadFile() ************\n" << std::endl;{
// 	// 	struct Request
// 	// 	{
// 	// 		const std::string method;
// 	// 		const std::string uri;
// 	// 		const std::string body;
// 	// 		int expected;
// 	// 	};

// 	// 	Request requests [] = {
// 	// 		{"POST", "/uploads/new.txt", "hi", 201},
// 	// 		{"POST", "/uploads/", "", 400},
// 	// 		{"POST", "/uploads/%2e%2e%2fx", "", 400},
// 	// 		{"POST", "/images", "", 405},
// 	// 		{"POST", "/uploads/a%20b.txt", "", 201}
// 	// 	};

// 	// 	std::remove("www/uploads/a b.txt");
// 	// 	std::remove("www/uploads/new.txt");
// 	// 	for (size_t i = 0; i < (sizeof(requests)/sizeof(requests[0])); i++)
// 	// 	{
// 	// 		FileResult res = handleFileRequest(Servers[0], requests[i].method, requests[i].uri, requests[i].body);
// 	// 		std::cout << "Request: "
// 	// 		<< requests[i].method << " "
// 	// 		<< requests[i].uri << " "
// 	// 		<< requests[i].body << " : "
// 	// 		<< (requests[i].expected == res.status ? "OK " : "EXPECTED ")
// 	// 		<< (requests[i].expected == res.status ? 0 : requests[i].expected)
// 	// 		<< std::endl;
// 	// 		std::cout << "res.location: " << res.location << std::endl;
// 	// 		if (requests[i].expected != res.status)
// 	// 			std::cout << "\tGOT " << res.status << std::endl;
// 	// 		if (i == 0)
// 	// 		{
// 	// 			res = handleFileRequest(Servers[0], requests[i].method, requests[i].uri, requests[i].body);
// 	// 			std::cout << "Request: "
// 	// 			<< requests[i].method << " "
// 	// 			<< requests[i].uri << " "
// 	// 			<< requests[i].body << " : "
// 	// 			<< (requests[i].expected == res.status ? "OK " : "EXPECTED ")
// 	// 			<< (requests[i].expected == res.status ? 0 : requests[i].expected)
// 	// 			<< std::endl;
// 	// 			std::cout << "res.location: " << res.location << std::endl;
// 	// 			if (requests[i].expected != res.status)
// 	// 				std::cout << "\tGOT " << res.status << std::endl;
// 	// 		}
// 	// 	}
// 	// }

// 	}
// 	catch (std::exception& e)
// 	{
// 		std::cerr << "\033[1;31m Error:\033[0m " << e.what() << std::endl;
// 		return 2;
// 	}
// 	return 0;
// }