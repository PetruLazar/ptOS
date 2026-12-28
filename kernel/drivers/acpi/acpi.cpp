#include "acpiinternal.h"
#include "aml/aml.h"
#include "../../debug/verbose.h"
#include "../../cpu/ports.h"
#include "../pci.h"

using namespace std;

namespace ACPI
{
	static constexpr char RSDPsignature[] = "RSD PTR ";
	static constexpr uint RSDPsignatureLen = 8;

	const word* const EBDAbaseAddressPtr = (word*)0xffffffff8000040e;
	static constexpr uint maxEBDAsearch = 1024;

	const char* const mainBIOSlower = (char*)0x000E0000;
	const char* const mainBIOSupper = (char*)0x000FFFFF;

	class RSDP
	{
	public:
		const char signature[8];
		byte checksum;
		const char OEMId[6];
		byte revision;
		dword rsdtAddr;

		// revision 2.0 fields
		dword tableLength;
		qword xsdtAddr;
		byte extChecksum;
		byte reserved[3];
		
		inline byte doChecksum() { return ACPI::doChecksum((byte*)this, 20); }
		inline byte doChecksumV2() { return ACPI::doChecksum((byte*)this, 36); }
	};
	class RSDT : public GenericSDT
	{
	public:
		uint tableEntries[0];

		inline qword getEntryCount() { return (header.length - sizeof(header)) / 4; }
		inline bool checkSignature() { return GenericSDT::checkSignature("RSDT"); }
	};
	class XSDT : public GenericSDT
	{
	public:
		UnalignedField<qword> tableEntries[0];

		inline qword getEntryCount() { return (header.length - sizeof(header)) / 8; }
		inline bool checkSignature() { return GenericSDT::checkSignature("XSDT"); }
	};

	RSDP* rsdp = nullptr;

	RSDT* rsdt = nullptr;
	XSDT* xsdt = nullptr;

	ACPINamedObject* rootScope;

	class PredefinedScope : public ACPINamedObject
	{
	public:
		PredefinedScope() : ACPINamedObject(predefinedScopeType) { }

		virtual void DisplayContents(string& indentation) override
		{
			cout << indentation << "Scope (" << GetSimpleName() << ") {\n";
			indentation += "  ";
			for (auto elem : children) elem->DisplayContents(indentation);
			indentation.erase(indentation.length() - 2, 2);
			cout << indentation << "}\n";
		}
	};

	void LocateRootTable()
	{
		// locate RSDP
		const char* ebda = (const char*)((ull)(*EBDAbaseAddressPtr) << 4);
		if (rsdp == nullptr)
		{
			// search in EBDA
			for (const char* iterator_rsdp = ebda; iterator_rsdp < ebda + maxEBDAsearch; iterator_rsdp += 16)
			{
				rsdp = (RSDP*)iterator_rsdp;
				for (int j = 0; j < RSDPsignatureLen; j++)
				{
					if (iterator_rsdp[j] != RSDPsignature[j])
					{
						rsdp = nullptr;
						break;
					}
				}
				if (rsdp != nullptr)
					break;
			}
		}

		if (rsdp == nullptr)
		{
			// search in main BIOS area
			for (const char* iterator_rsdp = mainBIOSlower; iterator_rsdp < mainBIOSupper; iterator_rsdp += 16)
			{
				rsdp = (RSDP*)iterator_rsdp;
				for (int j = 0; j < RSDPsignatureLen; j++)
				{
					if (iterator_rsdp[j] != RSDPsignature[j])
					{
						rsdp = nullptr;
						break;
					}
				}
				if (rsdp != nullptr)
					break;
			}
		}

		if (rsdp == nullptr)
		{
			VERBOSE_LOG("ACPI RSDP not found. Skipping...\n");
			return;
		}
		
		// RSDP located; do some validation
		bool valid = true;

		// for now, only support version 0 directly
		if (rsdp->doChecksum() != 0) valid = false;
		if (rsdp->revision >= 2)
		{
			if (rsdp->doChecksumV2() != 0) valid = false;
		}

		if (!valid)
		{
			rsdp = nullptr;
			VERBOSE_LOG("ACPI RSDP validation failed. Skipping...\n");
			return;
		}

		GenericSDT *sdt;
		if (rsdp->revision >= 2)
		{
			// use XSDT
			xsdt = (XSDT*)rsdp->xsdtAddr;
			sdt = xsdt;

			if (xsdt->checkSignature() == false)
				valid = false;
		}
		else
		{
			// use RSDT
			rsdt = (RSDT*)(qword)rsdp->rsdtAddr;
			sdt = rsdt;

			if (rsdt->checkSignature() == false)
				valid = false;
		}

		// validate root table
		if (!valid || sdt->doChecksum() != 0)
		{
			xsdt = nullptr;
			rsdt = nullptr;
			VERBOSE_LOG("ACPI root table validation failed. Skipping...\n");
			return;
		}
	}
	void CreateACPIRootNamespace()
	{
		rootScope = new PredefinedScope();
		rootScope->add("_GPE", new PredefinedScope());
		rootScope->add("_PR_", new PredefinedScope());
		rootScope->add("_SB_", new PredefinedScope());
		rootScope->add("_SI_", new PredefinedScope());
		rootScope->add("_TZ_", new PredefinedScope());
	}

	void Initialize() // RSDP will come from EFI bootloader in the future
	{
		// locate root table pointer
		LocateRootTable();

		CreateACPIRootNamespace();

		if (rsdt != nullptr || xsdt != nullptr)
		{
			FADT::Initialize();
			MADT::Initialize();
			DSDT::Initialize();
			SSDT::Initialize();
		}
	}
	ACPINamedObject* GetRootNamespace() { return rootScope; }
	void CleanUp()
	{
		delete rootScope;
	}

	void listRootEntries()
	{
		if (xsdt != nullptr)
		{
			// parse XSDT
			cout << "XSDT content:\n";
			ull count = xsdt->getEntryCount();
			for (ull i = 0; i < count; i++)
			{
				GenericSDT* table = (GenericSDT*)(qword)xsdt->tableEntries[i];

				cout << "\tLocated " << string(table->header.signature, 4);
				if (table->doChecksum() != 0) cout << " (checksum failed)";
				cout << '\n';
			}
		}
		else if (rsdt != nullptr)
		{
			// parse RSDT
			cout << "RSDT content:\n";
			ull count = rsdt->getEntryCount();
			for (ull i = 0; i < count; i++)
			{
				GenericSDT* table = (GenericSDT*)(qword)rsdt->tableEntries[i];

				cout << "\tLocated " << string(table->header.signature, 4);
				if (table->doChecksum() != 0) cout << " (checksum failed)";
				cout << '\n';
			}
		}
		else
		{
			cout << "No root ACPI table found or validation failed.\n";
		}
	}

	GenericSDT* getTable(const char tableId[4], int idx)
	{
		GenericSDT* retVal = nullptr;
		if (xsdt != nullptr)
		{
			// parse XSDT
			ull count = xsdt->getEntryCount();
			for (ull i = 0; i < count; i++)
			{
				GenericSDT* table = (GenericSDT*)(qword)xsdt->tableEntries[i];

				if (table->checkSignature(tableId) && idx-- == 0)
				{
					retVal = table;
					break;
				}
			}
		}
		else if (rsdt != nullptr)
		{
			// parse RSDT
			ull count = rsdt->getEntryCount();
			for (ull i = 0; i < count; i++)
			{
				GenericSDT* table = (GenericSDT*)(qword)rsdt->tableEntries[i];

				if (table->checkSignature(tableId) && idx-- == 0)
				{
					retVal = table;
					break;
				}
			}
		}

		if (retVal != nullptr && retVal->doChecksum() != 0)
			retVal = nullptr;

		return retVal;
	}

	void ACPIField::DisplayContents(std::string &indentation)
	{
		std::string opRegionPath;
		opRegion->getFullPath(opRegionPath);
		std::cout << indentation << "Field (" << GetSimpleName() << ", OpRegion \"" << opRegionPath << "\", bits " << bitOffset << '-' << (bitOffset + bitLen - 1);
		if (isBuffer) std::cout << ", buffer";
		std::cout << ")\n";
	}
	void ACPIOpRegion::access(ull bitOffset, uint bitLen, ACPIField::AccessType accessType, ACPIField::UpdateRule updateRule, bool write, int64_t &val)
	{
		ull width;
		switch (accessType)
		{
		case ACPIField::anyAcc:
		case ACPIField::byteAcc:
			width = 1;
			break;
		case ACPIField::wordAcc:
			width = 2;
			break;
		case ACPIField::dwordAcc:
			width = 4;
			break;
		case ACPIField::qwordAcc:
			width = 8;
			break;
		}

		if (regionSpace == SystemIO && width == 8)
			width = 4; // the IO address space does not support 64 bits single transfers
		else if (regionSpace == PCI_Config)
			width = 4;

		// check if that access width is enoough, up to a maximum of QWord; disabled for now
		// while (width < 8)
		// {
		// 	uint startThisWidth = bitOffset / (width * 8);
		// 	uint endThisWidth = (bitOffset + bitLen - 1) / (width * 8);

		// 	uint startNextWidth = bitOffset / (width * 8 * 2);
		// 	uint endNextWidth = (bitOffset + bitLen - 1) / (width * 8 * 2);

		// 	if (endNextWidth - startNextWidth + 1 < endThisWidth - startThisWidth + 1)
		// 	width *= 2;
		// }
		uint currentBit = 0;
		uint startUnit = bitOffset / (width * 8);
		uint endUnit = (bitOffset + bitLen - 1) / (width * 8);

		if (write)
		{
			for (uint i = startUnit; i <= endUnit; i++)
			{
				uint currOffset = bitOffset - i * width * 8;
				uint currBitLen = (i + 1) * width * 8 - bitOffset;
				if (currBitLen > bitLen) currBitLen = bitLen;

				ull buff = val & ((ull)(-1) << (64 - currBitLen) >> (64 - currBitLen));
				ull fieldMask = ((ull)(-1) << (64 - currBitLen) >> (64 - currBitLen - currOffset));
				switch (regionSpace)
				{
				case SystemMemory:
				{
					switch (width)
					{
						case 1:
						{
							byte writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								byte oldValue = ((volatile byte*)regionOffset)[i];
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							((volatile byte*)regionOffset)[i] = writeValue;
							break;
						}
						case 2:
						{
							word writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								word oldValue = ((volatile word*)regionOffset)[i];
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							((volatile word*)regionOffset)[i] = writeValue;
							break;
						}
						case 4:
						{
							dword writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								dword oldValue = ((volatile dword*)regionOffset)[i];
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							((volatile dword*)regionOffset)[i] = writeValue;
							break;
						}
						case 8:
						{
							qword writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								qword oldValue = ((volatile qword*)regionOffset)[i];
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							((volatile qword*)regionOffset)[i] = writeValue;
							break;
						}
					}
					break;
				}
				case SystemIO:
				{
					switch (width)
					{
						case 1:
						{
							byte writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								byte oldValue = inb(regionOffset + i * width);
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							outb(regionOffset + i * width, writeValue);
							break;
						}
						case 2:
						{
							word writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								word oldValue = inw(regionOffset + i * width);
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							outw(regionOffset + i * width, writeValue);
							break;
						}
						case 4:
						{
							dword writeValue = buff << currOffset;
							if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
							{
								dword oldValue = indw(regionOffset + i * width);
								writeValue |= (oldValue & ~fieldMask);
							}
							else if (updateRule == ACPIField::writeAsOnes)
							{
								writeValue |= ~fieldMask;
							}
							outdw(regionOffset + i * width, writeValue);
							break;
						}
					}
					break;
				}
				case PCI_Config:
				{
					ACPIName* name = (ACPIName*)get("_ADR", nameType);

					if (name == nullptr || name->object.getType() != AML::integerType)
					{
						// do not write anything
						break;
					}

					ull addr = (ull)name->object.readInt64();

					dword writeValue = buff << currOffset;
					if (currBitLen != width * 8 && updateRule == ACPIField::preserve)
					{
						dword oldValue = PCI::getConfigReg(0, addr >> 16, addr & 0xffff, regionOffset + i * width);
						writeValue |= (oldValue & ~fieldMask);
					}
					else if (updateRule == ACPIField::writeAsOnes)
					{
						writeValue |= ~fieldMask;
					}
					PCI::setConfigReg(0, addr >> 16, addr & 0xffff, regionOffset + i * width, writeValue);
					break;
				}
				case EmbeddedControl:
				case SMBus:
				case SystemCMOS:
				case PciBarTarget:
				case IPMI:
				case GeneralPurposeIO:
				case GenericSerialBus:
				case PCC:
				default:
					// not yet supported
					break;
				}
				
				val >>= currBitLen;
				bitOffset += currBitLen;
				bitLen -= currBitLen;
			}
		}
		else
		{
			ull v = 0;
			for (uint i = startUnit; i <= endUnit; i++)
			{
				ull buff;
				switch (regionSpace)
				{
				case SystemMemory:
				{
					switch (width)
					{
					case 1:
						buff = ((volatile byte*)regionOffset)[i];
						break;
					case 2:
						buff = ((volatile word*)regionOffset)[i];
						break;
					case 4:
						buff = ((volatile dword*)regionOffset)[i];
						break;
					case 8:
						buff = ((volatile qword*)regionOffset)[i];
						break;
					}
					break;
				}
				case SystemIO:
				{
					switch (width)
					{
					case 1:
						buff = inb(regionOffset + i * width);
						break;
					case 2:
						buff = inw(regionOffset + i * width);
						break;
					case 4:
						buff = indw(regionOffset + i * width);
						break;
					}
					break;
				}
				case PCI_Config:
				{
					// get _ADR of device
					ACPIName* name = (ACPIName*)get("_ADR", nameType);

					if (name == nullptr || name->object.getType() != AML::integerType)
					{
						buff = 0;
						break;
					}

					ull addr = (ull)name->object.readInt64();
					buff = PCI::getConfigReg(0, addr >> 16, addr & 0xffff, regionOffset + i * width);
					break;
				}
				case EmbeddedControl:
				case SMBus:
				case SystemCMOS:
				case PciBarTarget:
				case IPMI:
				case GeneralPurposeIO:
				case GenericSerialBus:
				case PCC:
				default:
					// not yet supported;
					buff = 0;
					break;
				}

				uint currBitLen = (i + 1) * width * 8 - bitOffset;
				if (currBitLen > bitLen) currBitLen = bitLen;

				buff >>= bitOffset - i * width * 8;
				buff <<= 64 - currBitLen;
				buff >>= 64 - currBitLen;

				v |= buff << currentBit;
				bitOffset += currBitLen;
				currentBit += currBitLen;
				bitLen -= currBitLen;
			}
			val = v;
		}
	}
	void ACPIBufferField::access(bool write, int64_t &val)
	{
		vector<byte> &vec = *buffer.readObject<vector<byte>>();

		// range check
		if ((bitOffset + bitLen - 1) / 8 >= vec.getSize())
		{
			if (!write)
				val = 0;

			return;
		}

		if (bitOffset % 8 == 0)
		{
			switch (bitLen)
			{
			case 8:
			{
				if (write)
				{
					vec[bitOffset / 8] = val;
				}
				else
				{
					val = vec[bitOffset / 8];
				}
				return;
			}
			case 16:
			{
				if (write)
				{
					(word&)vec[bitOffset / 8] = val;
				}
				else
				{
					val = (word&)vec[bitOffset / 8];
				}
				return;
			}
			case 32:
			{
				if (write)
				{
					(dword&)vec[bitOffset / 8] = val;
				}
				else
				{
					val = (dword&)vec[bitOffset / 8];
				}
				return;
			}
			case 64:
			{
				if (write)
				{
					(qword&)vec[bitOffset / 8] = val;
				}
				else
				{
					val = (qword&)vec[bitOffset / 8];
				}
				return;
			}
			}
		}

		// unaligned access is not supported yet
		if (!write)
			val = 0;

		return;
	}

	void DisplayRootNamespace()
	{
		string indentation = "";
		GetRootNamespace()->DisplayContents(indentation);
	}

	bool ValidateResourceChecksum(ResourceBuffer& rsrc)
	{
		ResourceExtractor extractor(rsrc);

		while (extractor.Get<AnyResource>())
		{
			// do nothing, just traverse
		}

		if (!extractor.fin_success()) return false; // ResourceBuffer is malformed

		byte checksum = extractor.Get<EndTagResource>()->checksum;

		if (checksum == 0) return true; // no checksum

		for (ull i = rsrc.getSize() - 2; i != (ull)-1; i--)
			checksum += rsrc[i];

		return checksum == 0;
	}

	bool EvaluateResource(ACPINamedObject* name, AML::AMLDataObject& retVal, AML::ExpressionType expectedType)
	{
		if (name == nullptr) return false;

		switch (name->GetScopeType())
		{
		case ACPINamedObject::methodType:
		{
			ACPIMethod* obj = (ACPIMethod*)name;
			if (AML::ExecuteMethod(obj, retVal) == false) return false;
			return retVal.getType() == expectedType;
		}
		case ACPINamedObject::nameType:
		{
			ACPIName* obj = (ACPIName*)name;
			retVal.assign(obj->object);
			return retVal.getType() == expectedType;
		}
		}

		return false;
	}
	inline bool EvaluateResource(const string& name, AML::AMLDataObject& retVal, AML::ExpressionType expectedType)
	{
		return EvaluateResource(GetRootNamespace()->get(name), retVal, expectedType);
	}

	bool GetPCIRoutingTable(PCIInterruptTable& routTable)
	{
		AML::AMLDataObject prt;
		if (AML::ExecuteMethod("_SB_PCI0_PRT", prt) == false || prt.getType() != AML::packageType)
			return false;

		AML::PackageObject& package = *prt.readObject<AML::PackageObject>();
		for (auto& prtEntry : package)
		{
			if (prtEntry.getType() != AML::packageType)
				return false;

			AML::PackageObject& entryPackage = *prtEntry.readObject<AML::PackageObject>();
			if (entryPackage.getSize() != 4 ||
				entryPackage[0].getType() != AML::integerType || ((entryPackage[0].readInt64() & 0xffff) != 0xffff) ||
				entryPackage[1].getType() != AML::integerType || (ull)entryPackage[1].readInt64() > PCIInterruptTableEntry::INTD ||
				(entryPackage[2].getType() != AML::integerType && entryPackage[2].getType() != AML::stringType) ||
				(entryPackage[2].getType() == AML::integerType && entryPackage[2].readInt64() != 0) ||
				entryPackage[3].getType() != AML::integerType
			)
			{
				return false;
			}
		}

		ACPIMethod* prtMethod = (ACPIMethod*)GetRootNamespace()->get("_SB_PCI0_PRT", ACPINamedObject::methodType);
		if (prtMethod == nullptr) return false;

		routTable.resize(package.getSize());
		for (ull i = 0; i < package.getSize(); i++)
		{
			auto& entry = routTable[i];
			auto& prtEntry = *package[i].readObject<AML::PackageObject>();
			entry.device = prtEntry[0].readInt64() >> 16;
			entry.pin = (PCIInterruptTableEntry::PCIInterruptPin)prtEntry[1].readInt64();
			entry.interruptLinkDevice = nullptr;
			entry.sourceIdx = prtEntry[3].readInt64();

			if (prtEntry[2].getType() == AML::stringType)
			{
				entry.interruptLinkDevice = prtMethod->get(*prtEntry[2].readObject<string>(), ACPINamedObject::deviceType);

				if (entry.interruptLinkDevice == nullptr) return false;
			}
		}

		return true;
	}

	bool PCIInterruptLinkDevice_GetPossibleSettings(void* PCIlinkDevice, ResourceBuffer& res)
	{
		if (PCIlinkDevice == nullptr) return false;

		AML::AMLDataObject retVal;
		if (EvaluateResource(((ACPIDevice*)PCIlinkDevice)->get("_PRS"), retVal, AML::bufferType) == false)
			return false;

		res = *retVal.readObject<vector<byte>>();
		return ValidateResourceChecksum(res);
	}
	bool PCIInterruptLinkDevice_GetCurrentSettings(void* PCIlinkDevice, ResourceBuffer& res)
	{
		if (PCIlinkDevice == nullptr) return false;

		AML::AMLDataObject retVal;
		if (EvaluateResource(((ACPIDevice*)PCIlinkDevice)->get("_CRS"), retVal, AML::bufferType) == false)
			return false;
			
		res = *retVal.readObject<vector<byte>>();
		return ValidateResourceChecksum(res);
	}

	void DevTmp()
	{
		
	}
}