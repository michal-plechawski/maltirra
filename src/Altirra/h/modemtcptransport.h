// Native transport boundary for the shared TCP modem worker.
// Socket ownership stays on the modem worker; Wake() is also callable by its owner.
#ifndef f_AT_MODEMTCPTRANSPORT_H
#define f_AT_MODEMTCPTRANSPORT_H

#include <atomic>
#include <memory>
#include <vd2/system/vdtypes.h>
#include "modemtcp.h"

struct ATModemTCPTransportEvents {
	bool mbReadable = false;
	bool mbWritable = false;
	bool mbClosing = false;
};

class IATModemTCPTransport {
public:
	virtual ~IATModemTCPTransport() = default;

	// Blocks until connected/accepted, failed or cancelled. Wake interrupts waits.
	// Startup allocation, lookup, bind and connection errors retain their phase.
	virtual bool Start(const char *address, const char *service, uint32 port, bool ipv6,
		const std::atomic<bool>& exit, ATModemPhase& phase, ATModemEvent& error) = 0;
	virtual bool GetPeerAddress(VDStringA& address, uint32& port) = 0;
	virtual bool Wait(bool read, bool write, ATModemTCPTransportEvents& events) = 0;

	// Positive: byte count; receive zero: EOF; -1: would block; -2: error.
	virtual sint32 Recv(void *data, uint32 length) = 0;
	virtual sint32 Send(const void *data, uint32 length) = 0;
	virtual ATModemEvent GetLastError() const = 0;
	virtual void Wake() = 0;
	virtual void Close() = 0;
};

// Returns a transport with a usable wake event/pipe, or nullptr on allocation failure.
std::unique_ptr<IATModemTCPTransport> ATCreateModemTCPTransport();

#endif
