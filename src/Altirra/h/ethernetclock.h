//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2013 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#ifndef f_AT_ETHERNETCLOCK_H
#define f_AT_ETHERNETCLOCK_H
#include <at/atcore/scheduler.h>
#include <at/atnetwork/ethernet.h>

class ATEthernetSimClock final : public IATSchedulerCallback, public IATEthernetClock {
public:
	static const float kTicksPerSecond;
	static const float kSecondsPerTick;

	ATEthernetSimClock();
	~ATEthernetSimClock();

	void Init(ATScheduler *slowSched);
	void Shutdown();

	uint32 GetTimestamp(sint32 offsetMS) override;
	sint32 SubtractTimestamps(uint32 t1, uint32 t2) override;
	uint32 AddClockEvent(uint32 timestamp, IATEthernetClockEventSink *sink, uint32 userid) override;
	void RemoveClockEvent(uint32 eventid) override;

public:
	void OnScheduledEvent(uint32 id) override;

protected:
	void DispatchEvents();

	ATScheduler *mpSlowScheduler;
	ATEvent *mpNextEvent;

	struct HeapEvent {
		uint32 mTimestamp;
		uint32 mEventIdx;
	};

	vdfastvector<HeapEvent> mHeap;

	struct Event {
		IATEthernetClockEventSink *mpSink;
		uint32 mHeapIdx;
		uint32 mUserId;
	};

	vdfastvector<Event> mEvents;
	uint32 mEventFreeChain;
};

#endif
