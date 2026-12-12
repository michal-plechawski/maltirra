// Native sender for a portable TCP urgent-data contract.
#ifndef f_ATTEST_MODEMTCPNATIVEFIXTURE_H
#define f_ATTEST_MODEMTCPNATIVEFIXTURE_H
#include <vd2/system/function.h>

// Listen on localhost:0, run connect(port), accept, send A IAC, urgent DM, B,
// then close. Both native senders must preserve the same stream byte order.
bool ATTestModemTCPSendUrgentPeer(const vdfunction<bool(uint16)>& connect);

#endif
