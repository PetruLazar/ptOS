#pragma once
#include "aml/aml.h"
#include "acpi.h"

namespace ACPI
{
	inline byte doChecksum(byte* addr, qword len)
	{
		byte checksum = 0;
		for (qword i = 0; i < len; i++)
			checksum += addr[i];
		return checksum;
	}

	namespace TableId
	{
		static constexpr char RSDT[] = "RSDT";
		static constexpr char XSDT[] = "XSDT";

		static constexpr char MADT[] = "APIC";
		static constexpr char FADT[] = "FACP";
		static constexpr char SSDT[] = "SSDT";
	}

	class SDTHeader
	{
	public:
		const char signature[4];
		dword length;
		byte revision;
		byte checksum;
		const char OEMId[6];
		const char OEMTableId[8];
		dword OEMRevision;
		dword creatorId;
		dword creatorRevision;

		inline uint signatureAsUInt() const { return *(uint*)signature; }
	};
	class GenericSDT
	{
	public:
		SDTHeader header;

		inline byte doChecksum() const { return ACPI::doChecksum((byte*)this, header.length); }
		inline bool checkSignature(const char expectedSignature[4]) const { return *(uint*)expectedSignature == header.signatureAsUInt(); }
		template <class FieldType> inline bool ContainsField(const FieldType& fieldPtr) const volatile
		{
			ull fieldAddr = (ull)&fieldPtr;
			ull tableAddr = (ull)this;

			return (fieldAddr >= tableAddr) && (fieldAddr < tableAddr + header.length) && (fieldAddr + sizeof(fieldPtr) <= tableAddr + header.length);
		}
	};

	class DefinitionBlockSDT : public GenericSDT
	{
	public:
		byte definitionBlock[0];

		inline ull GetDefinitionBlockLen() const
		{
			return header.length - ((ull)&definitionBlock - (ull)this);
		}
	};

	GenericSDT* getTable(const char tableId[4], int idx = 0);

	class ACPINamedObject;

	ACPINamedObject* GetRootNamespace();

	class ACPINamedObject
	{
	public:
		enum ScopeType : byte
		{
			predefinedScopeType,
			deviceType,
			methodType,
			nameType,
			opRegionType,
			fieldType,
			bufferSubFieldType,

			anyType
		};

	private:
		ScopeType scopeType;
		std::string simpleName;
		ACPINamedObject *parent;

	protected:
		std::vector<ACPINamedObject*> children;

		ACPINamedObject(ScopeType scopeType) : scopeType(scopeType) { }

		virtual ACPINamedObject* getChild(const std::string& simpleName, ScopeType desiredType = anyType)
		{
			for (auto elem : children)
			{
				if (elem->GetSimpleName() == simpleName && (desiredType == anyType || desiredType == elem->GetScopeType()))
					return elem;
			}

			return nullptr;
		}
		virtual bool addChild(const std::string& simpleName, ACPINamedObject* obj)
		{
			if (getChild(simpleName) != nullptr) return false; // duplicate

			obj->parent = this;
			obj->simpleName = simpleName;
			children.push_back(obj);
			return true;
		}

	public:
		virtual ~ACPINamedObject()
		{
			if (parent != nullptr)
			{
				for (ull i = 0; i < parent->children.getSize(); i++)
				{
					if (parent->children[i] == this)
					{
						parent->children.erase(i);
						break;
					}
				}
			}

			for (auto elem : children)
			{
				elem->parent = nullptr;
				delete elem;
			}
		}

		inline const std::string& GetSimpleName() { return simpleName; }
		ScopeType GetScopeType() { return scopeType; }

		virtual ACPINamedObject* get(const std::string& name, ScopeType desiredType = anyType)
		{
			ACPINamedObject* current = this;
			const char* cstr = name.data();
			ull len = name.length();
			bool applySearchRules = true;

			if (len != 0 && cstr[0] == '\\')
			{
				current = GetRootNamespace();
				cstr++;
				len--;
				applySearchRules = false;
			}

			while (len != 0 && cstr[0] == '^')
			{
				current = current->parent;
				
				if (current == nullptr) return nullptr;
				
				applySearchRules = false;
				cstr++;
				len--;
			}

			if (applySearchRules && len == 4)
			{
				while (true)
				{
					ACPINamedObject* child = current->getChild(std::string(cstr, 4));

					if (child != nullptr)
					{
						current = child;
						break;
					}

					current = current->parent;
					if (current == nullptr) return nullptr;
				}
			}
			else
			{
				while (len != 0)
				{
					current = current->getChild(std::string(cstr, 4));

					if (current == nullptr) return nullptr;

					cstr += 4;
					len -= 4;
				}
			}

			if (desiredType == anyType || desiredType == current->GetScopeType())
			{
				return current;
			}

			return nullptr;
		}
		virtual bool add(const std::string& name, ACPINamedObject* obj)
		{
			if (name.length() == 4)
			{
				return addChild(name, obj);
			}

			std::string parentpath(name.data(), name.length() - 4);
			std::string simpleName(name.data() + parentpath.length(), 4);

			ACPINamedObject* scope = get(parentpath);
			if (scope == nullptr) return false;

			return scope->addChild(simpleName, obj);
		}
		virtual void getFullPath(std::string& output)
		{
			if (parent == nullptr)
			{
				output = "\\";
				return;
			}

			parent->getFullPath(output);
			output += simpleName;
		}

		virtual void DisplayContents(std::string& indentation) = 0;
	};
	class ACPIDevice : public ACPI::ACPINamedObject
	{
	public:
		ACPIDevice() : ACPINamedObject(deviceType) { }

		virtual void DisplayContents(std::string& indentation) override
		{
			std::cout << indentation << "Device (" << GetSimpleName() << ") {\n";
			indentation += "  ";
			for (auto elem : children) elem->DisplayContents(indentation);
			indentation.erase(indentation.length() - 2, 2);
			std::cout << indentation << "}\n";
		}
	};
	class ACPIName : public ACPI::ACPINamedObject
	{
	private:
		virtual ACPINamedObject* getChild(const std::string& simpleName, ScopeType desiredType = anyType) override { return nullptr; }
		virtual bool addChild(const std::string& simpleName, ACPINamedObject* obj)  override { return false; }

	public:
		AML::AMLDataObject object;

		ACPIName(const AML::AMLDataObject &obj) : ACPINamedObject(nameType)
		{
			object.assign(obj);
		}

		virtual void DisplayContents(std::string &indentation) override
		{
			std::cout << indentation << "Name (" << GetSimpleName() << ", " << object << ")\n";
		}
	};
	class ACPIMethod : public ACPI::ACPINamedObject
	{
	public:
		const ACPI::DefinitionBlockSDT* currentDefinitionBlockTable;
		union Flags
		{
			byte raw;
			struct
			{
				byte argCount : 3;
				byte serialized : 1;
				byte syncLevel : 4;
			} fields;
		} flags;
		const byte* methodStart;
		ull methodLen;

		ACPIMethod(const ACPI::DefinitionBlockSDT* definitionBlockTable, const byte* methodStart, ull methodLen, byte flags) : currentDefinitionBlockTable(definitionBlockTable), methodStart(methodStart), methodLen(methodLen), ACPINamedObject(methodType)
		{
			this->flags.raw = flags;
		}

		virtual void DisplayContents(std::string &indentation) override
		{
			std::cout << indentation << "Method (" << GetSimpleName() << ", " << flags.fields.argCount << " args, " << (flags.fields.serialized ? "S" : "nS") << ", Sync " << flags.fields.syncLevel << "), { " << methodLen << " bytes... } at " << (void*)methodStart;
			if (children.getSize() > 0)
			{
				std::cout << " {\n";
				indentation += "  ";
				for (auto elem : children) elem->DisplayContents(indentation);
				indentation.erase(indentation.length() - 2, 2);
				std::cout << indentation << "}\n";
			}
			else
			{
				std::cout << '\n';
			}
		}
	};
	class ACPIOpRegion;
	class ACPIField : public ACPI::ACPINamedObject
	{
	private:
		virtual ACPINamedObject* getChild(const std::string& simpleName, ScopeType desiredType = anyType) override { return nullptr; }
		virtual bool addChild(const std::string& simpleName, ACPINamedObject* obj)  override { return false; }

	public:
		enum AccessType : byte
		{
			anyAcc,
			byteAcc,
			wordAcc,
			dwordAcc,
			qwordAcc,
			bufferAcc
		};
		enum UpdateRule : byte
		{
			preserve,
			writeAsOnes,
			writeAsZeroes
		};

		ACPIOpRegion* opRegion;
		uint bitOffset;
		byte bitLen;
		union Flags {
			byte raw;
			struct
			{
				AccessType accessType : 4;
				byte lockRule : 1; // 1 = lock
				UpdateRule updateRule : 2;
			} fields;
		} flags;
		bool isBuffer;

		ACPIField(ACPIOpRegion* opRegion, uint bitOffset, byte bitLen, byte flags, bool isBuffer) : opRegion(opRegion), bitOffset(bitOffset), bitLen(bitLen), isBuffer(isBuffer), ACPINamedObject(fieldType)
		{
			this->flags.raw = flags;
		}

		virtual void DisplayContents(std::string &indentation) override;
	};
	class ACPIBufferField : public ACPI::ACPINamedObject
	{
	private:
		virtual ACPINamedObject* getChild(const std::string& simpleName, ScopeType desiredType = anyType) override { return nullptr; }
		virtual bool addChild(const std::string& simpleName, ACPINamedObject* obj)  override { return false; }

	public:
		AML::AMLDataObject buffer;
		uint bitOffset;
		uint bitLen;

		ACPIBufferField(const AML::AMLDataObject& buffer, uint bitOffset, uint bitLen) : buffer(buffer), bitOffset(bitOffset), bitLen(bitLen), ACPINamedObject(bufferSubFieldType) {}

		virtual void DisplayContents(std::string & indentation) override
		{
			std::cout << indentation << "BufferField (" << GetSimpleName() << ", " << bitLen / 8 << " bytes at Idx " << bitOffset / 8 << ")\n";
		}

		void access(bool write, int64_t &val);
	};
	class ACPIOpRegion : public ACPI::ACPINamedObject
	{
	private:
		virtual ACPINamedObject* getChild(const std::string& simpleName, ScopeType desiredType = anyType) override { return nullptr; }
		virtual bool addChild(const std::string& simpleName, ACPINamedObject* obj)  override { return false; }

	public:
		enum RegionSpace : byte
		{
			SystemMemory,
			SystemIO,
			PCI_Config,
			EmbeddedControl,
			SMBus,
			SystemCMOS,
			PciBarTarget,
			IPMI,
			GeneralPurposeIO,
			GenericSerialBus,
			PCC
		} regionSpace;
		ull regionOffset;
		ull regionLen;

		ACPIOpRegion(RegionSpace regionSpace, ull regionOffset, ull regionLen) : regionSpace(regionSpace), regionOffset(regionOffset), regionLen(regionLen), ACPINamedObject(opRegionType) { }

		virtual void DisplayContents(std::string &indentation) override
		{
			std::cout << indentation << "OpRegion (" << GetSimpleName() << ", space " << regionSpace << ", at 0x" << std::ostream::base::hex << regionOffset << std::ostream::base::dec << ", " << regionLen << " bytes)\n";
		}

		void access(ull bitOffset, uint bitLen, ACPIField::AccessType accessType, ACPIField::UpdateRule updateRule, bool write, int64_t &val);
	};
}