# FileSystem

This component handles all the POST, DELETE and GET requests sent to a specific ServerConfig server, as defined in the Server_Configuration component.

## Interface

As required by the CBD (Component Based Development) approach, this component interacts with others through the following interface:

```
FileResult	handleFileRequest(const ServerConfig& server, 
							const std::string& method, 
							const std::string& uri,
							const std::string& body);
```

Notice that:
- "server" is the targeted ServerConfig object;
- "method" is the intended method;
- "uri" is the Uniform Resource Identifier;
- "body" is the body of the request, if there is any.

## Constraints

This component does not build the HTTP response, and does not fill error pages (bodies of 4xx/5xx are empty for now), nor enforce client_max_body_size (413).

Component takes const ServerConfig&, so the caller must pick the right server first (Host/port).

It expects the path with the query string optionally attached, starting with /, not already decoded (it decodes %XX itself).

Body for GET/DELETE should be empty and is ignored.

Regarding uploading behavior, it takes the raw body, rives the name of the file from the URI after the location path, and never overwrites (409). Also multipart/form-data isn't supported yet

## Status Codes
```
Status					When
  200				file or listing served
  201				upload created (location set)
  204				file deleted
  301 / 3xx			location redirect, or folder URI without trailing / (location set)
  400				unsafe or malformed URI, bad upload name
  403				forbidden path, directory delete, location without upload_dir
  404				no matching location, or path missing
  405				method not allowed in that location
  409				upload target already exists
  500				unexpected failure
```

## Allowed Methods

Allowed methods are defined by the Server_Configuration component and dealt accoringly. If the method is not allowed for a specific location, return status is 405.

## Body

For the POST method, the body is comprised of the binary stream to be uploaded to the server, given everything else is correct.

## Returned Type

This component returns a type FileResult, as follows:

```
struct FileResult
{
	int			status;
	std::string	body;
	std::string	contentType;
	std::string	location;
};
```

The fields in this struct are:
- status: HTTP status code. Initialized as 500;
- body: the binary stream to be used in the case of a valid GET request, or autoindex HTML;
- contentType: HTTP standard types of contents (for more detail, check below);
- location: used for upload 201 (URI of the new file). Also redirection location, if applicable.

Types -> Extensions are:
- types["html"]	= "text/html";
- types["htm"]	= "text/html";
- types["css"]	= "text/css";
- types["js"]	= "application/javascript";
- types["txt"]	= "text/plain";
- types["png"]	= "image/png";
- types["jpg"]	= "image/jpeg";
- types["jpeg"]	= "image/jpeg";
- types["gif"]	= "image/gif";
- types["ico"]	= "image/x-icon";
- types["pdf"]	= "application/pdf";