#include "Cgi.hpp"

// poll() reported an error or hangup on the script's stdin pipe without
// it being writable: the script closed its input (it may have exited
// early). Nothing more can be sent, so stop writing and keep reading
// whatever output the script produced.
void Cgi::onInputClosed()
{
	closeInFd();
}

// The script's stdout pipe ended (hangup with no data left, or an error):
// treat it as end of output, then finish once the child is reaped.
void Cgi::onOutputClosed()
{
	closeOutFd();
	_eofReached = true;
	reapChild(false);
	finalizeIfReady();
}
