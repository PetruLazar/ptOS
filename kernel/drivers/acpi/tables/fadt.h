#pragma once

namespace ACPI
{
	namespace FADT
	{
		void Initialize();

		volatile void* GetDSDT();
	}
}