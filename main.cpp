#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cerrno>
#include <ctime>
#include <dirent.h>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>
#include "Server_Configuration/includes/Configuration.hpp"
#include "Network/NetworkManage.hpp"
#include "EventLoop/EventLoop.hpp"
#include "FileSystem/FileSysInterface.hpp"
#include "Cgi/Cgi.hpp"

// int main(int argc, char** argv)
// {
// 	if (argc != 2)
// 	{
//  		std::cerr << "\033[1;31mError:\033[0m Usage: ./WebServer config_files/<configuration_file>" << std::endl;
//  		return 1;
//  	}

// 	// Parsing ade
// 	std::vector<ServerConfig>	Servers;
// 	Servers = getAllServers(argv[1]);

// 	// Network socket, puertos and ip for all servers
// 	NetworkManage Network = NetworkManage(Servers);
// 	Network.initialize();

// 	// Elevenlopp acept and response
// 	ElentLoop event = ElentLoop(Servers, Network);
// 	event.acceptPoll();
// }

static int g_passed = 0;
static int g_failed = 0;

static void check(bool cond, const std::string& label)
{
	if (cond)
	{
		++g_passed;
		std::cout << "  [PASS] " << label << std::endl;
	}
	else
	{
		++g_failed;
		std::cerr << "  [FAIL] " << label << std::endl;
	}
}

static bool writeTempConfig(const std::string& path, const std::string& content)
{
	std::ofstream out(path.c_str(), std::ios::out | std::ios::trunc);
	if (!out.is_open())
		return false;
	out << content;
	out.close();
	return !out.fail();
}

static bool configThrows(const std::string& content)
{
	const std::string tmpPath = "/tmp/webserv_test_cfg.conf";
	if (!writeTempConfig(tmpPath, content))
		return false;
	bool threw = false;
	try
	{
		std::vector<ServerConfig> servers = getAllServers(tmpPath);
		(void)servers;
	}
	catch (const std::exception&)
	{
		threw = true;
	}
	unlink(tmpPath.c_str());
	return threw;
}

static void driveCgiWithPoll(Cgi& cgi, int& writeEvents, int& readEvents)
{
	writeEvents = 0;
	readEvents = 0;
	cgi.start();
	while (!cgi.isDone())
	{
		struct pollfd pfds[2];
		nfds_t nfds = 0;
		int rfd = cgi.getReadFd();
		int wfd = cgi.getWriteFd();
		if (rfd >= 0)
		{
			pfds[nfds].fd = rfd;
			pfds[nfds].events = POLLIN;
			pfds[nfds].revents = 0;
			++nfds;
		}
		if (wfd >= 0)
		{
			pfds[nfds].fd = wfd;
			pfds[nfds].events = POLLOUT;
			pfds[nfds].revents = 0;
			++nfds;
		}
		int r = (nfds > 0) ? poll(pfds, nfds, 100) : poll(NULL, 0, 10);
		if (r > 0)
		{
			for (nfds_t i = 0; i < nfds; ++i)
			{
				if (pfds[i].fd == wfd && (pfds[i].revents & (POLLOUT | POLLERR | POLLHUP)))
				{
					++writeEvents;
					cgi.onWritable();
				}
				if (pfds[i].fd == rfd && (pfds[i].revents & (POLLIN | POLLHUP | POLLERR)))
				{
					++readEvents;
					cgi.onReadable();
				}
			}
		}
		cgi.tryFinish(time(NULL));
	}
}

static void testServerConfiguration()
{
	std::cout << "\n=== 1. Server_Configuration ===" << std::endl;

	std::vector<ServerConfig> servers = getAllServers("config_files/standard.config");
	check(servers.size() == 2, "standard.config loads 2 servers");
	check(servers[0].getName() == "main.local", "server[0] server_name == main.local");
	check(servers[1].getName() == "images.local", "server[1] server_name == images.local");

	const ServerConfig& srv = servers[0];
	const LocationConfig* loc = srv.findLocation("/uploads/file.txt");
	check(loc != NULL && loc->getPath() == "/uploads", "findLocation(/uploads/file.txt) -> /uploads");

	loc = srv.findLocation("/uploads?foo=1");
	check(loc != NULL && loc->getPath() == "/uploads", "findLocation(/uploads?foo=1) -> /uploads");

	loc = srv.findLocation("/uploads_evil/file.txt");
	check(loc != NULL && loc->getPath() == "/", "findLocation(/uploads_evil/file.txt) -> / (segment boundary)");

	loc = srv.findLocation("/testing");
	check(loc != NULL && loc->getPath() == "/", "findLocation(/testing) -> / (segment boundary)");

	loc = srv.findLocation("/test/sub");
	check(loc != NULL && loc->getPath() == "/test", "findLocation(/test/sub) -> /test");

	check(srv.getRootFor(*loc) == "www", "getRootFor inherits server root www");

	check(configThrows(
		"server {\n"
		"  listen 127.0.0.1:8080;\n"
		"  root www;\n"
		"  client_max_body_size 1M;\n"
		"  client_max_body_size 2M;\n"
		"  location / { methods GET; }\n"
		"}\n"),
		"reject duplicate client_max_body_size");

	check(configThrows(
		"server {\n"
		"  listen 127.0.0.1:8080;\n"
		"  root www;\n"
		"  location / { methods GET GET; }\n"
		"}\n"),
		"reject duplicate method in single methods directive");

	check(configThrows(
		"server {\n"
		"  listen 127.0.0.1:8080;\n"
		"  root www;\n"
		"  location / { methods GET; methods POST; }\n"
		"}\n"),
		"reject repeated methods directive in location");

	check(configThrows(
		"server {\n"
		"  listen 127.0.0.1:8080;\n"
		"  root www;\n"
		"  client_max_body_size 99999999999999999999999999;\n"
		"  location / { methods GET; }\n"
		"}\n"),
		"reject numeric overflow in client_max_body_size");

	check(configThrows(
		"server {\n"
		"  listen 127.0.0.1:70000;\n"
		"  root www;\n"
		"  location / { methods GET; }\n"
		"}\n"),
		"reject out-of-range port 70000");

	check(configThrows(
		"server {\n"
		"  listen 127.0.0.1:8080;\n"
		"  root www;\n"
		"  location /cgi-bin { methods GET; cgi_ext . /usr/bin/python3; }\n"
		"}\n"),
		"reject bare '.' in cgi_ext");

	check(configThrows(
		"server {\n"
		"  listen 127.0.0.1:8080;\n"
		"  server_name dup.local;\n"
		"  root www;\n"
		"  location / { methods GET; }\n"
		"}\n"
		"server {\n"
		"  listen 127.0.0.1:8080;\n"
		"  server_name dup.local;\n"
		"  root www;\n"
		"  location / { methods GET; }\n"
		"}\n"),
		"reject duplicate host:port + server_name");
}

static void testFileSystem()
{
	std::cout << "\n=== 2. FileSystem (using www/) ===" << std::endl;

	std::vector<ServerConfig> servers = getAllServers("config_files/standard.config");
	const ServerConfig& srv = servers[0];

	LocationConfig autoLoc;
	autoLoc.setPath("/test");
	autoLoc.setAutoIndex(true);

	FileResult r = serveDirectory("www/test", "", autoLoc);
	check(r.status == 301 && r.location == "/", "serveDirectory empty URI -> 301 / (no OOB)");

	r = serveDirectory("www/test", "/test?a=1", autoLoc);
	check(r.status == 301 && r.location == "/test/?a=1", "serveDirectory /test?a=1 -> 301 /test/?a=1");

	r = serveDirectory("www/test", "/test/?a=1", autoLoc);
	check(r.status == 200 && r.contentType == "text/html", "serveDirectory /test/?a=1 -> 200 autoindex");
	check(r.body.find("<h1>Index of /test/</h1>") != std::string::npos, "autoindex heading strips ?query");
	check(r.body.find("&lt;b&gt;bold.txt") != std::string::npos, "autoindex escapes HTML in filenames");
	check(r.body.find("a&amp;b.txt") != std::string::npos, "autoindex escapes ampersand in filenames");
	check(r.body.find("my%20file%231.txt") != std::string::npos, "autoindex URL-encodes hrefs");
	check(r.body.find("sub/") != std::string::npos, "autoindex appends / to subdirectories");

	r = handleFileRequest(srv, "GET", "/", "");
	check(r.status == 200 && r.contentType == "text/html" && !r.body.empty(), "GET / serves www/index.html");

	r = handleFileRequest(srv, "GET", "/old-page", "");
	check(r.status == 301 && r.location == "/new-page", "GET /old-page -> 301 /new-page");

	r = handleFileRequest(srv, "GET", "/uploads/a.txt", "");
	check(r.status == 405, "GET /uploads/a.txt -> 405 (method not allowed)");

	r = handleFileRequest(srv, "POST", "/uploads_evil/x.txt", "blocked");
	check(r.status == 405, "POST /uploads_evil/x.txt -> 405 (isolated from /uploads)");

	// POST create -> overwrite -> DELETE lifecycle on www/uploads/test_upload.txt
	const std::string uploadFilePath = "www/uploads/test_upload.txt";
	unlink(uploadFilePath.c_str());

	r = handleFileRequest(srv, "POST", "/uploads/test_upload.txt", "hello v1");
	std::string content;
	check(r.status == 201 && r.location == "/uploads/test_upload.txt", "POST create -> 201 + Location");
	check(readFileBinary(uploadFilePath, content) && content == "hello v1", "uploaded file content matches v1");

	r = handleFileRequest(srv, "POST", "/uploads/test_upload.txt", "overwrite v2");
	check(r.status == 200 && r.location == "/uploads/test_upload.txt", "POST overwrite -> 200 + Location");
	check(readFileBinary(uploadFilePath, content) && content == "overwrite v2", "overwritten file content matches v2");

	r = handleFileRequest(srv, "POST", "/uploads/subdir", "nope");
	check(r.status == 403, "POST over directory www/uploads/subdir -> 403");

	r = handleFileRequest(srv, "POST", "/uploads/", "nope");
	check(r.status == 400, "POST empty filename -> 400");

	r = handleFileRequest(srv, "DELETE", "/uploads/subdir", "");
	check(r.status == 403, "handleFileRequest DELETE directory -> 403");

	r = deleteFile("www/uploads/subdir");
	check(r.status == 403, "deleteFile() direct directory guard -> 403");

	r = handleFileRequest(srv, "DELETE", "/uploads/test_upload.txt", "");
	check(r.status == 204, "DELETE uploaded file -> 204");

	r = handleFileRequest(srv, "DELETE", "/uploads/test_upload.txt", "");
	check(r.status == 404, "DELETE already-removed file -> 404");

	// buildPath trailing slash & security
	ServerConfig slashSrv;
	slashSrv.setRoot("www/");
	LocationConfig rootLoc;
	rootLoc.setPath("/");
	std::string builtPath, builtQuery;
	check(buildPath(slashSrv, rootLoc, "/index.html?x=1", builtPath, builtQuery)
		&& builtPath == "www/index.html" && builtQuery == "x=1",
		"buildPath strips trailing '/' from root (no double slash)");
	check(!buildPath(slashSrv, rootLoc, "/../Makefile", builtPath, builtQuery),
		"buildPath rejects /../ traversal");
	check(!buildPath(slashSrv, rootLoc, "/%2e%2e/Makefile", builtPath, builtQuery),
		"buildPath rejects %2e%2e traversal");

	// urlDecode high-bit bytes & %00
	std::string decoded;
	std::string highBit("%");
	highBit += static_cast<char>(0xFF);
	highBit += static_cast<char>(0xFE);
	check(!urlDecode(highBit, decoded), "urlDecode rejects high-bit bytes without UB");
	check(!urlDecode("abc%00def", decoded), "urlDecode rejects %00");
	check(urlDecode("hello%20world", decoded) && decoded == "hello world", "urlDecode decodes %20");

	// getContentType & readFileBinary
	check(getContentType("www/INDEX.HTML") == "text/html", "getContentType case-insensitive .HTML");
	check(getContentType("www/images/download.jpeg") == "image/jpeg", "getContentType .jpeg");
	check(getContentType("www/dir.d/noext") == "application/octet-stream", "getContentType dot only in dir");
	check(readFileBinary("www/cgi-bin/secret.py", content) && content.empty(), "readFileBinary handles empty file");
	check(!readFileBinary("www/test", content), "readFileBinary fails cleanly on directory (file.bad())");
}

static void testCgi()
{
	std::cout << "\n=== 3. Cgi (poll() loop + runCgi() using www/cgi-bin/) ===" << std::endl;

	// 3a. buildEnv unit tests
	{
		CgiRequest req;
		req.headers["Content-Type"] = "application/json";
		req.headers["Content-Length"] = "999";
		req.headers["content-length"] = "888";
		req.headers["X-My-Header"] = "val";
		req.method = "POST";
		req.scriptName = "/cgi-bin/test.py";
		req.scriptPath = "www/cgi-bin/test.py";
		req.query = "q=1";
		req.body = "hello";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		std::vector<std::string> env = buildEnv(req);
		bool hasCT = false, hasHttpCT = false, hasHttpCL = false, hasCL5 = false, hasCustom = false;
		for (size_t i = 0; i < env.size(); ++i)
		{
			if (env[i] == "CONTENT_TYPE=application/json") hasCT = true;
			if (env[i].find("HTTP_CONTENT_TYPE=") == 0) hasHttpCT = true;
			if (env[i].find("HTTP_CONTENT_LENGTH=") == 0) hasHttpCL = true;
			if (env[i] == "CONTENT_LENGTH=5") hasCL5 = true;
			if (env[i] == "HTTP_X_MY_HEADER=val") hasCustom = true;
		}
		check(hasCT && !hasHttpCT, "buildEnv maps mixed-case Content-Type -> CONTENT_TYPE");
		check(hasCL5 && !hasHttpCL, "buildEnv skips Content-Length/content-length headers and sets CONTENT_LENGTH=5");
		check(hasCustom, "buildEnv maps X-My-Header -> HTTP_X_MY_HEADER");
	}

	// 3b. parseCgiOutput unit tests
	{
		FileResult r = parseCgiOutput("Location: /next\r\n\r\n");
		check(r.status == 302 && r.location == "/next", "parseCgiOutput Location without Status -> 302");

		r = parseCgiOutput("Status: 301 Moved Permanently\r\nLocation: /perm\r\n\r\n");
		check(r.status == 301 && r.location == "/perm", "parseCgiOutput explicit Status 301 + Location");

		r = parseCgiOutput("Status: 999 Bad\r\n\r\n");
		check(r.status == 502, "parseCgiOutput rejects Status > 599 -> 502");

		r = parseCgiOutput("Status: abc\r\n\r\n");
		check(r.status == 502, "parseCgiOutput rejects non-numeric Status -> 502");

		r = parseCgiOutput("Status: 200abc\r\n\r\n");
		check(r.status == 502, "parseCgiOutput rejects trailing garbage in Status -> 502");

		r = parseCgiOutput("NoSeparatorHere");
		check(r.status == 502, "parseCgiOutput missing header separator -> 502");
	}

	LocationConfig loc;
	loc.setPath("/cgi-bin");
	loc.addCgi(".py", "/usr/bin/python3");

	// 3c. GET hello.py via poll()
	{
		CgiRequest req;
		req.method = "GET";
		req.scriptName = "/cgi-bin/hello.py";
		req.scriptPath = "www/cgi-bin/hello.py";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		Cgi cgi(loc, req, 42);
		int wEvents = 0, rEvents = 0;
		driveCgiWithPoll(cgi, wEvents, rEvents);

		check(cgi.getClientFd() == 42, "Cgi preserves clientFd == 42");
		check(cgi.getReadFd() == -1 && cgi.getWriteFd() == -1, "Cgi closes all pipe FDs on completion");
		check(cgi.getResult().status == 200 && cgi.getResult().contentType == "text/html", "poll() GET hello.py -> 200 text/html");
		check(cgi.getResult().body.find("<h1>This is a header</h1>") != std::string::npos, "hello.py body matches");
		check(cgi.response().find("HTTP/1.1 200 OK\r\n") == 0, "Cgi::response() starts with HTTP/1.1 200 OK");
	}

	// 3d. GET relread.py (tests chdir into www/cgi-bin + env vars)
	{
		CgiRequest req;
		req.headers["Content-Type"] = "text/plain";
		req.headers["Content-Length"] = "0";
		req.headers["X-Custom"] = "abc";
		req.method = "GET";
		req.scriptName = "/cgi-bin/relread.py";
		req.scriptPath = "www/cgi-bin/relread.py";
		req.query = "k=v";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		Cgi cgi(loc, req, 7);
		int wEvents = 0, rEvents = 0;
		driveCgiWithPoll(cgi, wEvents, rEvents);

		const std::string& b = cgi.getResult().body;
		check(cgi.getResult().status == 200, "relread.py -> 200");
		check(b.find("DATA=relative-ok") != std::string::npos, "chdir() allows relative file open inside www/cgi-bin");
		check(b.find("QUERY=k=v") != std::string::npos && b.find("CT=text/plain") != std::string::npos
			&& b.find("CUSTOM=abc") != std::string::npos && b.find("HTTP_CL=MISSING") != std::string::npos,
			"relread.py receives expected CGI environment variables");
	}

	// 3e. POST > 128 KB body non-blocking multiplexing (echo_large.py)
	{
 		std::cerr << "\033[1;31mError:\033[0m Usage: ./WebServer config_files/<configuration_file>" << std::endl;
 		return (1);
 	}

	try
	{
		std::vector<ServerConfig>	Servers;
		Servers = getAllServers(argv[1]);

		// Network socket, puertos and ip for all servers
		NetworkManage Network = NetworkManage(Servers);
		Network.initialize();

		// Elevenlopp acept and response
		EventLoop event = EventLoop(Servers, Network);
		event.acceptPoll();

		return (0);
	}

	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return (1);
	}
}
