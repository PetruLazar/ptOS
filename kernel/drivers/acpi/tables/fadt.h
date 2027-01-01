#pragma once

namespace ACPI
{
	namespace FADT
	{
		void Initialize();

		volatile void* GetDSDT();
		bool GetSCI_INT(int& int_no);
	}
}