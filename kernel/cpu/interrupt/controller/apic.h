#pragma once
#include "../../cpuid.h"
#include "ioapic.h"
// #include "../irq.h"

namespace APIC
{
	inline bool DetectPresence()
	{
		dword unused, edx;
		cpuid(1, unused, unused, unused, edx);
		return (edx >> 9) & 0x1;
	}

	void Initialize(byte irqOffset);
	void CleanUp();

	void EnableIOAPICIRQ(byte irq_no, IRQ::IRQAttributes attr);
	void EndOfInterrupt();
}