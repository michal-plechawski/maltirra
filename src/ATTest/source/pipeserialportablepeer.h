#ifndef f_ATTEST_PIPESERIALPORTABLEPEER_H
#define f_ATTEST_PIPESERIALPORTABLEPEER_H

#include <cstddef>
#include <cstdint>

namespace PipeSerialPortable {
	class Peer {
	public:
		Peer() = default;
		~Peer();
		Peer(const Peer&) = delete;
		Peer& operator=(const Peer&) = delete;

		bool Connect(const wchar_t *name, uint32_t timeoutMs = 3000);
		bool Send(const uint8_t *data, size_t size, uint32_t timeoutMs = 3000);
		bool Receive(uint8_t *data, size_t size, uint32_t timeoutMs = 3000);
		bool WaitDisconnected(uint32_t timeoutMs = 3000);
		void Close();

	private:
		intptr_t mHandle = -1;
	};
}

#endif
