#pragma once
#include "../../../cpu/interrupt/controller/ioapic.h"
#include <vector.h>

namespace ACPI
{
	namespace MADT
	{
		void Initialize();
		void Display();
		
		void GetIOAPICList(std::vector<APIC::IOAPIC*> &ioapics);
		bool GetInterruptSourceOverride(byte legacy_irq_no, byte &gsi_no, IRQ::IRQAttributes& attr);
	}
}