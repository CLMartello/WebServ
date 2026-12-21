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
		CgiRequest req;
		req.headers["Content-Type"] = "application/octet-stream";
		req.method = "POST";
		req.scriptName = "/cgi-bin/echo_large.py";
		req.scriptPath = "www/cgi-bin/echo_large.py";
		req.body = "START123" + std::string(163824, 'Z') + "END67890";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		Cgi cgi(loc, req, 9);
		int wEvents = 0, rEvents = 0;
		driveCgiWithPoll(cgi, wEvents, rEvents);

		check(cgi.getResult().status == 200, "POST 160 KB echo_large.py -> 200 (no pipe deadlock)");
		check(wEvents >= 2, "POST 160 KB required multiple non-blocking POLLOUT writes");
		check(cgi.getResult().body.find("len=163840 head=START123 tail=END67890") != std::string::npos,
			"POST 160 KB body received intact by CGI");
	}

	// 3f. Location without Status -> 302 (redirect.py)
	{
		CgiRequest req;
		req.method = "GET";
		req.scriptName = "/cgi-bin/redirect.py";
		req.scriptPath = "www/cgi-bin/redirect.py";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		Cgi cgi(loc, req, 10);
		int wEvents = 0, rEvents = 0;
		driveCgiWithPoll(cgi, wEvents, rEvents);

		check(cgi.getResult().status == 302 && cgi.getResult().location == "/target-page",
			"redirect.py -> 302 /target-page");
		std::string resp = cgi.response();
		check(resp.find("HTTP/1.1 302 Found\r\n") == 0
			&& resp.find("Location: /target-page\r\n") != std::string::npos,
			"redirect.py serialized HTTP/1.1 302 response");
	}

	// 3g. Custom Status + multiple Set-Cookie headers (status_cookies.py)
	{
		CgiRequest req;
		req.method = "GET";
		req.scriptName = "/cgi-bin/status_cookies.py";
		req.scriptPath = "www/cgi-bin/status_cookies.py";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		Cgi cgi(loc, req, 11);
		int wEvents = 0, rEvents = 0;
		driveCgiWithPoll(cgi, wEvents, rEvents);

		const FileResult& res = cgi.getResult();
		std::string resp = cgi.response();
		check(res.status == 201 && res.body == "created", "status_cookies.py -> 201 + body");
		check(res.headers.size() == 3, "status_cookies.py preserves all 3 extra headers");
		check(resp.find("Set-Cookie: a=1; Path=/\r\n") != std::string::npos
			&& resp.find("Set-Cookie: b=2; HttpOnly\r\n") != std::string::npos
			&& resp.find("X-Powered-By: WebServ-Test\r\n") != std::string::npos
			&& resp.find("Content-Length: 7\r\n") != std::string::npos,
			"Cgi::response() serializes multiple Set-Cookie and custom headers");
	}

	// 3h. Invalid Status -> 502 (bad_status.py)
	{
		CgiRequest req;
		req.method = "GET";
		req.scriptName = "/cgi-bin/bad_status.py";
		req.scriptPath = "www/cgi-bin/bad_status.py";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		FileResult res = runCgi(loc, req);
		check(res.status == 502, "bad_status.py -> 502");
	}

	// 3i. Crash with empty stdout -> 502 (crash.py)
	{
		CgiRequest req;
		req.method = "GET";
		req.scriptName = "/cgi-bin/crash.py";
		req.scriptPath = "www/cgi-bin/crash.py";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		FileResult res = runCgi(loc, req);
		check(res.status == 502, "crash.py -> 502");
	}

	// 3j. Missing script -> 404
	{
		CgiRequest req;
		req.method = "GET";
		req.scriptName = "/cgi-bin/does_not_exist.py";
		req.scriptPath = "www/cgi-bin/does_not_exist.py";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		Cgi cgi(loc, req, 12);
		cgi.start();
		check(cgi.isDone() && cgi.getResult().status == 404
			&& cgi.getReadFd() == -1 && cgi.getWriteFd() == -1,
			"missing CGI script -> immediate 404 with no FDs opened");
	}

	// 3k. runCgi() with echo.py
	{
		CgiRequest req;
		req.headers["content-type"] = "text/plain";
		req.method = "POST";
		req.scriptName = "/cgi-bin/echo.py";
		req.scriptPath = "www/cgi-bin/echo.py";
		req.body = "hi there";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		FileResult res = runCgi(loc, req);
		check(res.status == 200 && res.body.find("got: hi there") != std::string::npos,
			"runCgi() POST echo.py -> 200 + echoed body");
	}

	// 3l. Mid-flight abort() on hang.py -> 502 + no FD/zombie leak
	{
		CgiRequest req;
		req.method = "GET";
		req.scriptName = "/cgi-bin/hang.py";
		req.scriptPath = "www/cgi-bin/hang.py";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		Cgi cgi(loc, req, 13);
		cgi.start();
		check(!cgi.isDone() && cgi.getReadFd() >= 0, "hang.py started non-blockingly");
		cgi.abort();
		check(cgi.isDone() && cgi.getResult().status == 502
			&& cgi.getReadFd() == -1 && cgi.getWriteFd() == -1,
			"abort() kills child, closes FDs, sets 502");
	}

	// 3m. Timeout on hang.py -> 504 + no zombie
	{
		std::cout << "  ... running 5s CGI timeout test (hang.py) ..." << std::endl;
		CgiRequest req;
		req.method = "GET";
		req.scriptName = "/cgi-bin/hang.py";
		req.scriptPath = "www/cgi-bin/hang.py";
		req.remoteAddr = "127.0.0.1";
		req.serverName = "main.local";
		req.serverPort = 8080;

		Cgi cgi(loc, req, 14);
		int wEvents = 0, rEvents = 0;
		driveCgiWithPoll(cgi, wEvents, rEvents);

		check(cgi.hasTimedOut(time(NULL)) && cgi.getResult().status == 504,
			"hang.py times out -> 504");
		check(cgi.response().find("HTTP/1.1 504 Gateway Timeout\r\n") == 0,
			"hang.py response() starts with HTTP/1.1 504 Gateway Timeout");
		check(cgi.getReadFd() == -1 && cgi.getWriteFd() == -1,
			"hang.py timeout closes all FDs");
	}

	// Confirm zero unreaped zombie children remain
	int wstatus = 0;
	pid_t leftover = waitpid(-1, &wstatus, WNOHANG);
	check(leftover == -1 && errno == ECHILD, "zero unreaped child/zombie processes remain");
}

static std::string toStrSize(size_t n)
{
	std::ostringstream oss;
	oss << n;
	return oss.str();
}

static std::string toStrInt(int n)
{
	std::ostringstream oss;
	oss << n;
	return oss.str();
}

static std::string ensureTrailingSlash(const std::string& s)
{
	if (s.empty() || s[s.size() - 1] != '/')
		return s + "/";
	return s;
}

static std::string stripTrailingSlashes(const std::string& s)
{
	std::string out = s;
	while (!out.empty() && out[out.size() - 1] == '/')
		out.erase(out.size() - 1);
	return out;
}

static bool hasMatchingExtension(const std::string& filename, const std::map<std::string, std::string>& cgiMap)
{
	for (std::map<std::string, std::string>::const_iterator it = cgiMap.begin(); it != cgiMap.end(); ++it)
	{
		const std::string& ext = it->first;
		if (filename.size() > ext.size()
			&& filename.compare(filename.size() - ext.size(), ext.size(), ext) == 0)
			return true;
	}
	return false;
}

static bool isNegativeCgiFixture(const std::string& name)
{
	return (name == "hang.py" || name == "crash.py" || name == "bad_status.py" || name == "secret.py");
}

static std::vector<std::string> listRegularFilesSorted(const std::string& dirPath)
{
	std::vector<std::string> files;
	DIR* dir = opendir(dirPath.c_str());
	if (!dir)
		return files;

	std::string base = ensureTrailingSlash(dirPath);
	struct dirent* ent;
	while ((ent = readdir(dir)) != NULL)
	{
		std::string name = ent->d_name;
		if (name.empty() || name[0] == '.')
			continue;
		if (getPathType(base + name) == PATH_FILE)
			files.push_back(name);
	}
	closedir(dir);
	std::sort(files.begin(), files.end());
	return files;
}

static std::string findCgiScript(const std::string& dirPath,
	const std::map<std::string, std::string>& cgiMap,
	const std::string& preferred)
{
	std::vector<std::string> files = listRegularFilesSorted(dirPath);
	if (!preferred.empty() && hasMatchingExtension(preferred, cgiMap))
	{
		for (size_t i = 0; i < files.size(); ++i)
		{
			if (files[i] == preferred)
				return preferred;
		}
	}
	std::string base = ensureTrailingSlash(dirPath);
	for (size_t i = 0; i < files.size(); ++i)
	{
		if (isNegativeCgiFixture(files[i]))
			continue;
		if (!hasMatchingExtension(files[i], cgiMap))
			continue;
		std::string content;
		if (readFileBinary(base + files[i], content) && !content.empty())
			return files[i];
	}
	return "";
}

static void printServerSummary(const std::vector<ServerConfig>& servers)
{
	std::cout << "\n=== Parsed Configuration Summary (" << servers.size()
		<< " server" << (servers.size() == 1 ? "" : "s") << ") ===" << std::endl;

	for (size_t i = 0; i < servers.size(); ++i)
	{
		const ServerConfig& srv = servers[i];
		std::cout << "\n[Server #" << i << "] name="
			<< (srv.getName().empty() ? "(default)" : srv.getName())
			<< " | root=" << (srv.getRoot().empty() ? "(none)" : srv.getRoot())
			<< " | client_max_body_size=" << srv.getMaxBodySize() << " bytes" << std::endl;

		const std::vector<_interfaceStruct>& ifaces = srv.getInterfaces();
		std::cout << "  listen: ";
		for (size_t j = 0; j < ifaces.size(); ++j)
		{
			if (j > 0)
				std::cout << ", ";
			std::cout << ifaces[j]._host << ":" << ifaces[j]._port;
		}
		std::cout << std::endl;

		const std::map<int, std::string>& errPages = srv.getErrorPages();
		if (!errPages.empty())
		{
			std::cout << "  error_pages: ";
			for (std::map<int, std::string>::const_iterator it = errPages.begin(); it != errPages.end(); ++it)
			{
				if (it != errPages.begin())
					std::cout << ", ";
				std::cout << it->first << " -> " << it->second;
			}
			std::cout << std::endl;
		}

		const std::vector<LocationConfig>& locs = srv.getLocations();
		std::cout << "  locations (" << locs.size() << "):" << std::endl;
		for (size_t j = 0; j < locs.size(); ++j)
		{
			const LocationConfig& loc = locs[j];
			std::cout << "    - " << loc.getPath();
			if (loc.getRedirectCode() != 0)
			{
				std::cout << " [return " << loc.getRedirectCode() << " -> " << loc.getRedirectTarget() << "]" << std::endl;
				continue;
			}
			std::cout << " [methods:";
			const std::vector<std::string>& methods = loc.getMethods();
			for (size_t m = 0; m < methods.size(); ++m)
				std::cout << " " << methods[m];
			std::cout << "]";
			if (loc.hasRoot())
				std::cout << " [root: " << loc.getRoot() << "]";
			if (!loc.getIndex().empty())
			{
				std::cout << " [index:";
				for (size_t k = 0; k < loc.getIndex().size(); ++k)
					std::cout << " " << loc.getIndex()[k];
				std::cout << "]";
			}
			if (loc.hasAutoIndex())
				std::cout << " [autoindex: on]";
			if (!loc.getUploadDir().empty())
				std::cout << " [upload_dir: " << loc.getUploadDir() << "]";
			if (!loc.getCgi().empty())
			{
				std::cout << " [cgi:";
				for (std::map<std::string, std::string>::const_iterator cit = loc.getCgi().begin();
					cit != loc.getCgi().end(); ++cit)
					std::cout << " " << cit->first << "=" << cit->second;
				std::cout << "]";
			}
			std::cout << std::endl;
		}
	}
}

static void validateErrorPages(const ServerConfig& srv, const std::string& tag)
{
	const std::map<int, std::string>& errPages = srv.getErrorPages();
	if (errPages.empty() || srv.getRoot().empty())
		return;

	std::string root = stripTrailingSlashes(srv.getRoot());
	for (std::map<int, std::string>::const_iterator it = errPages.begin(); it != errPages.end(); ++it)
	{
		std::string pagePath = root;
		if (!it->second.empty() && it->second[0] != '/')
			pagePath += "/";
		pagePath += it->second;

		PathType pt = getPathType(pagePath);
		if (pt == PATH_FILE)
		{
			FileResult r = serveFile(pagePath);
			check(r.status == 200 && !r.contentType.empty(),
				tag + " error_page " + toStrInt(it->first) + " (" + pagePath + ") readable -> 200 " + r.contentType);
		}
		else
		{
			std::cout << "  [INFO] " << tag << " error_page " << it->first
				<< " (" << pagePath << ") not present on disk (fallback error response will be used)" << std::endl;
		}
	}
}

static void validateCgiLocation(const ServerConfig& srv, const LocationConfig& loc,
	const std::string& tag, const std::string& dirPath, const std::string& baseSlash)
{
	std::string serverHost = srv.getName().empty() ? "localhost" : srv.getName();
	int serverPort = srv.getInterfaces().empty() ? 80 : srv.getInterfaces()[0]._port;

	// 1. Missing script -> immediate 404 with zero leaked FDs
	{
		CgiRequest req;
		req.method = loc.isMethodAllowed("GET") ? "GET" : loc.getMethods()[0];
		req.scriptName = baseSlash + "__webserv_missing_cgi" + loc.getCgi().begin()->first;
		req.scriptPath = ensureTrailingSlash(dirPath) + "__webserv_missing_cgi" + loc.getCgi().begin()->first;
		req.remoteAddr = "127.0.0.1";
		req.serverName = serverHost;
		req.serverPort = serverPort;

		Cgi cgi(loc, req, 100);
		cgi.start();
		check(cgi.isDone() && cgi.getResult().status == 404
			&& cgi.getReadFd() == -1 && cgi.getWriteFd() == -1,
			tag + " CGI missing script -> immediate 404, no FDs opened");
	}

	if (getPathType(dirPath) != PATH_DIRECTORY)
	{
		std::cout << "  [INFO] " << tag << " CGI directory '" << dirPath
			<< "' not present on disk; skipping live script execution" << std::endl;
		return;
	}

	// 2. Live GET CGI via non-blocking poll()
	if (loc.isMethodAllowed("GET"))
	{
		std::string script = findCgiScript(dirPath, loc.getCgi(), "hello.py");
		if (!script.empty())
		{
			CgiRequest req;
			req.method = "GET";
			req.scriptName = baseSlash + script;
			req.scriptPath = ensureTrailingSlash(dirPath) + script;
			req.query = "demo=1";
			req.remoteAddr = "127.0.0.1";
			req.serverName = serverHost;
			req.serverPort = serverPort;

			Cgi cgi(loc, req, 101);
			int wEvents = 0, rEvents = 0;
			driveCgiWithPoll(cgi, wEvents, rEvents);

			const FileResult& res = cgi.getResult();
			std::string rawResp = cgi.response();
			check(cgi.isDone() && cgi.getReadFd() == -1 && cgi.getWriteFd() == -1
				&& res.status >= 200 && res.status < 400
				&& rawResp.find("HTTP/1.1 ") == 0,
				tag + " CGI GET " + req.scriptName + " via poll() -> "
				+ toStrInt(res.status) + " (" + toStrSize(res.body.size()) + " bytes)");
		}
		else
		{
			std::cout << "  [INFO] " << tag << " no executable GET CGI script found in " << dirPath << std::endl;
		}
	}

	// 3. Live POST CGI via non-blocking poll()
	if (loc.isMethodAllowed("POST"))
	{
		std::string script = findCgiScript(dirPath, loc.getCgi(), "echo.py");
		if (!script.empty())
		{
			CgiRequest req;
			req.headers["Content-Type"] = "text/plain";
			req.method = "POST";
			req.scriptName = baseSlash + script;
			req.scriptPath = ensureTrailingSlash(dirPath) + script;
			req.body = "webserv-config-demo-payload";
			req.remoteAddr = "127.0.0.1";
			req.serverName = serverHost;
			req.serverPort = serverPort;

			Cgi cgi(loc, req, 102);
			int wEvents = 0, rEvents = 0;
			driveCgiWithPoll(cgi, wEvents, rEvents);

			const FileResult& res = cgi.getResult();
			std::string rawResp = cgi.response();
			bool bodyOk = (script != "echo.py")
				|| (res.body.find("webserv-config-demo-payload") != std::string::npos);
			check(cgi.isDone() && cgi.getReadFd() == -1 && cgi.getWriteFd() == -1
				&& res.status >= 200 && res.status < 400
				&& rawResp.find("HTTP/1.1 ") == 0 && bodyOk,
				tag + " CGI POST " + req.scriptName + " via poll() -> "
				+ toStrInt(res.status) + " (" + toStrSize(res.body.size()) + " bytes)");
		}
		else
		{
			std::cout << "  [INFO] " << tag << " no executable POST CGI script found in " << dirPath << std::endl;
		}
	}
}

static void validateLocation(const ServerConfig& srv, const LocationConfig& loc, const std::string& srvTag)
{
	const std::string& locPath = loc.getPath();
	const std::string tag = srvTag + " location " + locPath;
	const std::string baseSlash = ensureTrailingSlash(locPath);

	// 1. Routing & segment-boundary checks
	const LocationConfig* matched = srv.findLocation(locPath);
	check(matched != NULL && matched->getPath() == locPath,
		tag + " findLocation exact match");

	matched = srv.findLocation(locPath + "?demo=1");
	check(matched != NULL && matched->getPath() == locPath,
		tag + " findLocation strips ?query");

	if (locPath != "/")
	{
		std::string sibling = stripTrailingSlashes(locPath) + "_other";
		matched = srv.findLocation(sibling);
		check(matched == NULL || matched->getPath() != locPath,
			tag + " findLocation enforces '/' boundary on " + sibling);
	}

	// 2. Redirect location
	if (loc.getRedirectCode() != 0)
	{
		FileResult r = handleFileRequest(srv, "GET", locPath, "");
		check(r.status == loc.getRedirectCode() && r.location == loc.getRedirectTarget(),
			tag + " redirect -> " + toStrInt(r.status) + " " + r.location);
		return;
	}

	// 3. Disallowed HTTP methods -> 405
	const char* allMethods[3] = {"GET", "POST", "DELETE"};
	std::string firstAllowed;
	for (int m = 0; m < 3; ++m)
	{
		std::string method = allMethods[m];
		if (loc.isMethodAllowed(method))
		{
			if (firstAllowed.empty())
				firstAllowed = method;
		}
		else
		{
			FileResult r = handleFileRequest(srv, method, baseSlash + "__webserv_probe.txt", "");
			check(r.status == 405, tag + " disallowed " + method + " -> 405");
		}
	}

	// 4. Path traversal protection -> 400
	if (!firstAllowed.empty())
	{
		FileResult r1 = handleFileRequest(srv, firstAllowed, baseSlash + "../Makefile", "");
		check(r1.status == 400, tag + " traversal '../' (" + firstAllowed + ") -> 400");

		FileResult r2 = handleFileRequest(srv, firstAllowed, baseSlash + "%2e%2e/Makefile", "");
		check(r2.status == 400, tag + " encoded traversal '%2e%2e' (" + firstAllowed + ") -> 400");
	}

	// Resolve filesystem directory for this location
	std::string dirPath, query;
	bool pathBuilt = buildPath(srv, loc, baseSlash, dirPath, query);
	check(pathBuilt, tag + " buildPath(" + baseSlash + ") -> " + dirPath);
	if (!pathBuilt)
		return;

	PathType dirType = getPathType(dirPath);

	// 5. GET static directory / index / autoindex / file / 404
	if (loc.isMethodAllowed("GET"))
	{
		if (dirType == PATH_DIRECTORY)
		{
			if (locPath != "/" && locPath[locPath.size() - 1] != '/')
			{
				FileResult rRedir = handleFileRequest(srv, "GET", locPath, "");
				check(rRedir.status == 301 && rRedir.location == baseSlash,
					tag + " GET " + locPath + " -> 301 " + baseSlash);
			}

			bool hasIndexFile = false;
			const std::vector<std::string>& indexes = loc.getIndex();
			for (size_t k = 0; k < indexes.size(); ++k)
			{
				if (getPathType(ensureTrailingSlash(dirPath) + indexes[k]) == PATH_FILE)
				{
					hasIndexFile = true;
					break;
				}
			}

			FileResult rDir = handleFileRequest(srv, "GET", baseSlash, "");
			if (hasIndexFile)
			{
				check(rDir.status == 200 && !rDir.contentType.empty(),
					tag + " GET " + baseSlash + " serves index -> 200 " + rDir.contentType);
			}
			else if (loc.hasAutoIndex())
			{
				check(rDir.status == 200 && rDir.contentType == "text/html"
					&& rDir.body.find("<h1>Index of ") != std::string::npos,
					tag + " GET " + baseSlash + " serves autoindex -> 200 text/html");
			}
			else
			{
				check(rDir.status == 403,
					tag + " GET " + baseSlash + " (no index, autoindex off) -> 403");
			}

			// Serve a real static file from this directory if one exists and routes back to this location
			std::vector<std::string> files = listRegularFilesSorted(dirPath);
			for (size_t f = 0; f < files.size(); ++f)
			{
				if (!loc.getCgi().empty() && hasMatchingExtension(files[f], loc.getCgi()))
					continue;
				std::string fileUri = baseSlash + urlEncode(files[f]);
				const LocationConfig* fileLoc = srv.findLocation(fileUri);
				if (fileLoc == NULL || fileLoc->getPath() != locPath)
					continue;
				FileResult rFile = handleFileRequest(srv, "GET", fileUri, "");
				check(rFile.status == 200 && !rFile.contentType.empty(),
					tag + " GET " + fileUri + " -> 200 " + rFile.contentType
					+ " (" + toStrSize(rFile.body.size()) + " bytes)");
				break;
			}
		}
		else if (dirType == PATH_NOT_FOUND)
		{
			FileResult rMissingDir = handleFileRequest(srv, "GET", baseSlash, "");
			check(rMissingDir.status == 404,
				tag + " GET " + baseSlash + " (path '" + dirPath + "' not on disk) -> 404");
		}

		FileResult r404 = handleFileRequest(srv, "GET", baseSlash + "__webserv_nonexistent_404.txt", "");
		check(r404.status == 404, tag + " GET nonexistent file -> 404");
	}

	// 6. POST upload (+ overwrite + DELETE cleanup)
	if (loc.isMethodAllowed("POST"))
	{
		if (!loc.getUploadDir().empty())
		{
			const std::string demoName = "__webserv_demo_upload.txt";
			const std::string uploadUri = baseSlash + demoName;
			const std::string diskFile = ensureTrailingSlash(loc.getUploadDir()) + demoName;
			unlink(diskFile.c_str());

			FileResult rEmpty = handleFileRequest(srv, "POST", baseSlash, "payload");
			check(rEmpty.status == 400, tag + " POST empty filename -> 400");

			FileResult rCreate = handleFileRequest(srv, "POST", uploadUri, "demo payload v1");
			std::string diskContent;
			check(rCreate.status == 201 && rCreate.location == uploadUri
				&& readFileBinary(diskFile, diskContent) && diskContent == "demo payload v1",
				tag + " POST create " + uploadUri + " -> 201 + disk verified");

			FileResult rOverwrite = handleFileRequest(srv, "POST", uploadUri, "demo payload v2");
			check(rOverwrite.status == 200 && rOverwrite.location == uploadUri
				&& readFileBinary(diskFile, diskContent) && diskContent == "demo payload v2",
				tag + " POST overwrite " + uploadUri + " -> 200 + disk verified");

			if (loc.isMethodAllowed("DELETE"))
			{
				std::string delPath, delQuery;
				if (buildPath(srv, loc, uploadUri, delPath, delQuery) && getPathType(delPath) == PATH_FILE)
				{
					FileResult rDel = handleFileRequest(srv, "DELETE", uploadUri, "");
					check(rDel.status == 204, tag + " DELETE " + uploadUri + " -> 204");

					FileResult rDelAgain = handleFileRequest(srv, "DELETE", uploadUri, "");
					check(rDelAgain.status == 404, tag + " DELETE already removed -> 404");
				}
			}
			unlink(diskFile.c_str());
		}
		else if (loc.getCgi().empty())
		{
			FileResult rNoUpload = handleFileRequest(srv, "POST", baseSlash + "__webserv_no_upload.txt", "x");
			check(rNoUpload.status == 403, tag + " POST without upload_dir -> 403");
		}
	}

	// 7. DELETE safety checks on non-upload locations
	if (loc.isMethodAllowed("DELETE") && loc.getUploadDir().empty())
	{
		FileResult rDel404 = handleFileRequest(srv, "DELETE", baseSlash + "__webserv_nonexistent_del.txt", "");
		check(rDel404.status == 404, tag + " DELETE nonexistent file -> 404");

		if (dirType == PATH_DIRECTORY)
		{
			FileResult rDelDir = handleFileRequest(srv, "DELETE", baseSlash, "");
			check(rDelDir.status == 403, tag + " DELETE directory guard -> 403");
		}
	}

	// 8. CGI checks via non-blocking poll()
	if (!loc.getCgi().empty())
		validateCgiLocation(srv, loc, tag, dirPath, baseSlash);
}

static int runConfigValidation(const std::string& configPath)
{
	std::cout << "=========================================" << std::endl;
	std::cout << " Webserv Config Validation & Demo" << std::endl;
	std::cout << " Config: " << configPath << std::endl;
	std::cout << "=========================================" << std::endl;

	std::vector<ServerConfig> servers;
	try
	{
		servers = getAllServers(configPath);
	}
	catch (const std::exception& e)
	{
		std::cerr << "\n[FAIL] Configuration rejected by parser/validator:\n  " << e.what() << std::endl;
		return 1;
	}

	check(!servers.empty(), "configuration parsed with " + toStrSize(servers.size()) + " server(s)");
	printServerSummary(servers);

	std::cout << "\n=== End-to-End Module Validation ===" << std::endl;
	for (size_t i = 0; i < servers.size(); ++i)
	{
		const ServerConfig& srv = servers[i];
		std::string srvTag = "Server#" + toStrSize(i)
			+ "(" + (srv.getName().empty() ? "default" : srv.getName()) + ")";

		std::cout << "\n--- " << srvTag << " ---" << std::endl;
		validateErrorPages(srv, srvTag);

		const std::vector<LocationConfig>& locs = srv.getLocations();
		if (locs.empty())
		{
			check(srv.findLocation("/") == NULL, srvTag + " no locations -> findLocation(/) == NULL");
			FileResult r = handleFileRequest(srv, "GET", "/", "");
			check(r.status == 404, srvTag + " no locations -> GET / returns 404");
			continue;
		}

		for (size_t j = 0; j < locs.size(); ++j)
			validateLocation(srv, locs[j], srvTag);
	}

	int wstatus = 0;
	pid_t leftover = waitpid(-1, &wstatus, WNOHANG);
	check(leftover == -1 && errno == ECHILD, "zero unreaped child/zombie processes remain");

	std::cout << "\n=========================================" << std::endl;
	std::cout << "Config: " << configPath << std::endl;
	std::cout << "Passed: " << g_passed << " | Failed: " << g_failed << std::endl;
	std::cout << "=========================================" << std::endl;
	return (g_failed == 0) ? 0 : 1;
}

static int runUnitTests()
{
	testServerConfiguration();
	testFileSystem();
	testCgi();

	std::cout << "\n=========================================" << std::endl;
	std::cout << "Passed: " << g_passed << " | Failed: " << g_failed << std::endl;
	std::cout << "=========================================" << std::endl;
	return (g_failed == 0) ? 0 : 1;
}

// Alternative main: validates & demonstrates any configuration file passed as argv[1]
// (pass "--unit" to run the built-in unit test suite instead).
int main(int argc, char* argv[])
{
	if (argc != 2)
	{
		std::cerr << "Usage:\n"
			<< "  " << argv[0] << " <config_file>   Validate & demonstrate the given config file\n"
			<< "  " << argv[0] << " --unit          Run the built-in unit test suite\n";
		return 1;
	}

	if (std::string(argv[1]) == "--unit")
		return runUnitTests();

	return runConfigValidation(argv[1]);
}
