#pragma once
#include "../../../cpu/interrupt/ioapic.h"
#include <vector.h>

namespace ACPI
{
	namespace MADT
	{
		void Initialize();
		void Display();
		
		void GetIOAPICList(std::vector<APIC::IOAPIC*> &ioapics);
	}
}