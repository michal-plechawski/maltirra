#include <cmath>
#include <memory>
#include <utility>
#include <vd2/system/VDString.h>
#include <at/atcore/scheduler.h>
#include "antic.h"
#include "consoletext.h"
#include "debuggerlog.h"
#include "cassette.h"

namespace {
	constexpr uint32 kContextFlags = kATLogFlags_Timestamp | kATLogFlags_CassettePos
		| kATLogFlags_TimestampUs | kATLogFlags_TimestampRaw;
	struct LoggerState {
		vdfunction<void(const char *)> mSecondary;
		ATDebuggerLogContextProvider mContext;
	};
	std::shared_ptr<LoggerState> g_state;

	VDStringA FormatTag(ATLogChannel *channel, const LoggerState& state) {
		const uint32 requested = channel->GetTagFlags() & kContextFlags;
		ATDebuggerLogContext context {};
		const uint32 flags = requested && state.mContext ? state.mContext(requested, context) & requested : 0;
		VDStringA text;

		if (flags & kATLogFlags_Timestamp)
			text.append_sprintf("(%3d:%3d,%3d) ", (int)context.mFrame, (int)context.mVPos, (int)context.mHPos);

		if (flags & kATLogFlags_CassettePos) {
			if (!context.mbCassetteLoaded)
				text += "(---:--.---) ";
			else {
				const float t = context.mCassettePosition;
				const int mins = (int)(t / 60.0f);
				text.append_sprintf("(%3d:%06.3f) ", mins, t - (float)mins * 60.0f);
			}
		}

		if (flags & kATLogFlags_TimestampUs)
			text.append_sprintf("(%9.6f) ", std::fmod(context.mSimulatedSeconds, 100.0));

		if (flags & kATLogFlags_TimestampRaw)
			text.append_sprintf("%08X | ", context.mRawTick);

		text += channel->GetName();
		text += ": ";
		return text;
	}

	void Deliver(const std::shared_ptr<LoggerState>& state, const VDStringA& text) {
		if (g_state != state)
			return;
		ATConsoleWrite(text.c_str());
		if (g_state == state && state->mSecondary)
			state->mSecondary(text.c_str());
	}

	void Write(ATLogChannel *channel, const char *message) {
		const auto state = g_state;
		if (!state)
			return;
		VDStringA text = FormatTag(channel, *state);
		text.append(message);
		Deliver(state, text);
	}

	void WriteV(ATLogChannel *channel, const char *format, va_list args) {
		const auto state = g_state;
		if (!state)
			return;
		VDStringA text = FormatTag(channel, *state);
		text.append_vsprintf(format, args);
		Deliver(state, text);
	}
}

ATDebuggerLogContextProvider ATCreateDebuggerLogContextProvider(ATAnticEmulator& antic,
	ATCassetteEmulator& cassette, ATScheduler& scheduler, vdfunction<double()> elapsedSeconds)
{
	return [&antic, &cassette, &scheduler, seconds = std::move(elapsedSeconds)](uint32 requested, ATDebuggerLogContext& context) {
		const uint32 flags = requested & kContextFlags;
		uint32 available = flags;
		if (flags & kATLogFlags_Timestamp) {
			context.mFrame = antic.GetRawFrameCounter();
			context.mVPos = antic.GetBeamY();
			context.mHPos = antic.GetBeamX();
		}
		if (flags & kATLogFlags_CassettePos) {
			context.mbCassetteLoaded = cassette.IsLoaded();
			context.mCassettePosition = context.mbCassetteLoaded ? cassette.GetPosition() : 0;
		}
		if (flags & kATLogFlags_TimestampUs) {
			if (seconds)
				context.mSimulatedSeconds = seconds();
			else
				available &= ~kATLogFlags_TimestampUs;
		}
		if (flags & kATLogFlags_TimestampRaw)
			context.mRawTick = scheduler.GetTick();
		return available;
	};
}

void ATInitDebuggerLogging(vdfunction<void(const char *)> secondaryLogger, ATDebuggerLogContextProvider contextProvider) {
	auto state = std::make_shared<LoggerState>();
	state->mSecondary = std::move(secondaryLogger);
	state->mContext = std::move(contextProvider);
	g_state = std::move(state);
	ATLogSetWriteCallbacks(Write, WriteV);
}

void ATShutdownDebuggerLogging() {
	g_state.reset();
	ATLogSetWriteCallbacks([](ATLogChannel *, const char *) {}, [](ATLogChannel *, const char *, va_list) {});
}
