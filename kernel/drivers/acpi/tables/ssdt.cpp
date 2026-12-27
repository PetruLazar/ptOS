#include "ssdt.h"

#include "../aml/aml.h"
#include "../acpiinternal.h"
#include "../../../core/filesystem/filesystem.h" // temporary inclusion

namespace ACPI
{
	namespace SSDT
	{
		class SSDT : public DefinitionBlockSDT { };

		void Initialize()
		{
			// one or more SSDTs could be found in the root table
			ull idx = 0;

			while (true)
			{
				SSDT* ssdt = (SSDT*)getTable(TableId::SSDT, idx++);

				if (ssdt == nullptr) break;

				// AML::LoadDefinitionBlock(ssdt);
			} 
		}

		void Dump(const std::string16& destPath)
		{
			// one or more SSDTs could be found in the root table
			ull idx = 0;

			while (true)
			{
				SSDT* ssdt = (SSDT*)getTable(TableId::SSDT, idx++);

				if (ssdt == nullptr) break;

				// build the full path
				char idxStr[16];
				ulltos(idxStr, idx);
				std::string16 idxStr16;
				for (char c : std::string(idxStr))
					idxStr16.push_back(c);
				std::string16 path = destPath + u"/ssdt" + idxStr16 + u".bin";

				// try to write the file
				Filesystem::result res = Filesystem::WriteFile(path, (byte*)ssdt, ssdt->header.length);

				// if file is not found, try to create it
				if (res == Filesystem::result::fileDoesNotExist)
					res = Filesystem::CreateFile(path, (byte*)ssdt, ssdt->header.length);

				// handle result
				if (res != Filesystem::result::success)
				{
					std::cout << "File write failed: " << Filesystem::resultAsString(res) << '\n';
				}
				else
				{
					std::cout << "File write finished.\n";
				}
			}
		}
	}
}