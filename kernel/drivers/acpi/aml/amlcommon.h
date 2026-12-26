#pragma once
#include "types.h"
#include "../acpi.h"
#include <iostream.h>

#define STRINGIFY_HELPER(arg) #arg
#define STRINGIFY(arg) STRINGIFY_HELPER(arg)

#define AMLSwitchBasicOpcode(opCodeList)		\
{		\
	if (ctx.check(1))		\
	{		\
		ull opCode = ctx.peek<byte>();		\
		for (auto& OpCodeHandler : opCodeList)		\
		{		\
			if (opCode == OpCodeHandler.opCode)		\
			{		\
				ctx.pop<byte>();		\
				return OpCodeHandler.handler(ctx);		\
			}		\
		}		\
	}		\
}
#define AMLSwitchExtOpcode(extOpCodeList)		\
{		\
	if (ctx.check(2))		\
	{		\
		ull extOpCode = ctx.peek<word>();		\
		for (auto& OpCodeHandler : extOpCodeList)		\
		{		\
			if (extOpCode == OpCodeHandler.opCode)		\
			{		\
				ctx.pop<word>();		\
				return OpCodeHandler.handler(ctx);		\
			}		\
		}		\
	}		\
}
#define AMLSwitchOpcode(opCodeList, extOpCodeList)		\
{		\
	AMLSwitchExtOpcode(extOpCodeList);		\
	AMLSwitchBasicOpcode(opCodeList);		\
}
#define AMLSwitchBasicOpcodeOrFallback(opCodeList, fallbackOperation)		\
{		\
	AMLSwitchBasicOpcode(opCodeList);		\
		\
	/* no opCode match => fallbackOperation */		\
	return ((Operation)fallbackOperation)(ctx);		\
}
#define AMLSwitchExtOpcodeOrFallback(extOpCodeList, fallbackOperation)		\
{		\
	AMLSwitchExtOpcode(extOpCodeList);		\
		\
	/* no opCode match => fallbackOperation */		\
	return ((Operation)fallbackOperation)(ctx);		\
}
#define AMLSwitchOpcodeOrFallback(opCodeList, extOpCodeList, fallbackOperation)		\
{		\
	AMLSwitchOpcode(opCodeList, extOpCodeList);		\
		\
	/* no opCode match => fallbackOperation */		\
	return ((Operation)fallbackOperation)(ctx);		\
}

#define AMLThrow(errType, location) {		\
	ctx.stackTraceEntry(#location, STRINGIFY(__LINE__));	\
	return ctx.logError(errType);		\
}

#define AMLTrace(location) ctx.stackTraceEntry(#location, STRINGIFY(__LINE__))

#define AMLAssert(cond, errType, location) if (!(cond))		\
{		\
	ctx.stackTraceEntry(#location, STRINGIFY(__LINE__));		\
	return ctx.logError(errType);		\
}

#define AMLAssertPassthrough(func_call, location) if(!(func_call))		\
{		\
	ctx.stackTraceEntry(#location, STRINGIFY(__LINE__));		\
	return false;		\
}

#define AMLAssertPassthroughWithReturnValue(func_call, retVar, retType, errType, location) {	\
	AMLAssertPassthrough(func_call, location);		\
	AMLAssert(ctx.returnValue.getType() == retType, errType, location);		\
	retVar = ctx.returnValue.readInt64();		\
}

#define AMLAssertPassthroughWithReturnObject(func_call, retVar, retType, errType, location) {	\
	AMLAssertPassthrough(func_call, location);		\
	AMLAssert(ctx.returnValue.getType() == retType, errType, location);		\
	retVal = ctx.returnValue;		\
}

#define AMLLoopAssertPassthrough(func_call, location) {		\
	if(!(func_call))		\
	{		\
		ErrorType result = ctx.lastError;		\
		if (result == ErrorType::breakLoopRetCode)		\
		{		\
			ctx.stackTrace = "\n";		\
			ctx.lastError = ErrorType::noError;		\
			break;		\
		}		\
		ctx.stackTraceEntry(#location, STRINGIFY(__LINE__));		\
		return false;		\
	}		\
}

#define arraysize(arr) (sizeof(arr) / sizeof(arr[0]))

namespace AML
{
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
		AMLDataObject object;

		ACPIName(const AMLDataObject &obj) : ACPINamedObject(nameType)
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
			std::cout << indentation << "Method (" << GetSimpleName() << ", " << flags.fields.argCount << " args, " << (flags.fields.serialized ? "S" : "nS") << ", Sync " << flags.fields.syncLevel << "), { " << methodLen << " bytes... } at " << (void*)methodStart << " {\n";
			indentation += "  ";
			for (auto elem : children) elem->DisplayContents(indentation);
			indentation.erase(indentation.length() - 2, 2);
			std::cout << indentation << "}\n";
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
		AMLDataObject buffer;
		uint bitOffset;
		uint bitLen;

		ACPIBufferField(const AMLDataObject& buffer, uint bitOffset, uint bitLen) : buffer(buffer), bitOffset(bitOffset), bitLen(bitLen), ACPINamedObject(bufferSubFieldType) {}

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

	class AMLContext
	{
	public:
		const ACPI::DefinitionBlockSDT* currentDefinitionBlockTable;
		const byte *byteStream;
		ull length;

		AMLContext(const ACPI::DefinitionBlockSDT* definitionBlockTable, bool display = false)
		{
			// derive data from the input data
			this->currentDefinitionBlockTable = definitionBlockTable;
			this->byteStream = definitionBlockTable->definitionBlock;
			this->length = definitionBlockTable->GetDefinitionBlockLen();
			this->runtime = false;

			if (display) output_stream = &std::cout;
			else output_stream = &std::nullout;

			this->currentScope = ACPI::GetRootNamespace();
		}
		AMLContext(ACPIMethod* method, const std::vector<AMLDataObject> &args)
		{
			currentDefinitionBlockTable = method->currentDefinitionBlockTable;
			byteStream = method->methodStart;
			length = method->methodLen;
			runtime = true;

			output_stream = &std::nullout;
			currentScope = method;

			if (method->flags.fields.argCount != args.getSize())
			{
				lastError = incorrectArgCountError;
				return;
			}

			this->args.reserve(7);
			this->args.assign(args);
			locals.reserve(8);
			locals.resize(8);
		}
		~AMLContext()
		{
			if (runtime)
			{
				for (auto elem : addedObjects)
				{
					delete elem;
				}
			}
		}
		// context data
		bool runtime;
		std::vector<AMLDataObject> args;
		std::vector<AMLDataObject> locals;

		// context helpers
		inline byte GetIntegerSize()
		{
			return currentDefinitionBlockTable->header.revision < 2 ? 4 : 8;
		}

		// namespace management
		ACPI::ACPINamedObject* currentScope;
		std::vector<ACPI::ACPINamedObject*> addedObjects;
		inline bool addNamespaceObject(const std::string& name, ACPI::ACPINamedObject* object)
		{
			if (currentScope->add(name, object))
			{
				addedObjects.push_back(object);
				return true;
			}
			else
			{
				delete object;
				return logError(inexistentNamespaceError);
			}
		}
		inline bool addNamespaceObject(const AMLDataObject& name, ACPI::ACPINamedObject* object)
		{
			return addNamespaceObject(*name.readObject<std::string>(), object);
		}

		// context metadata
		struct
		{
			ACPIOpRegion* operationRegion;
			uint bitOffset;
			ACPIField::Flags flags;
		} fieldListMetadata;

		// sub-context handling
		std::vector<const byte*> subContextStream;
		std::vector<ull> subContextLength;
		void createSubcontext()
		{
			subContextStream.push_back(byteStream);
			subContextLength.push_back(length);
		}
		void limitSubcontext(ull newLength)
		{
			const byte* parentByteStream = subContextStream[subContextStream.getSize() - 1];
			length = newLength - (byteStream - parentByteStream);
		}
		void popSubContext()
		{
			const byte* newByteStream = byteStream;
			byteStream = subContextStream.pop_back();
			length = subContextLength.pop_back();

			ull diffLength = newByteStream - byteStream;
			byteStream += diffLength;
			length -= diffLength;
		}
		bool revertStream(ull count)
		{
			byteStream -= count;
			length += count;
			return true;
		}
		bool advanceStream(ull count)
		{
			if (length < count)
				return false;

			byteStream += count;
			length -= count;
			return true;
		}

		// stream helpers
		inline bool check(ull len)
		{
			return length >= len;
		}
		template <typename tn> tn peek()
		{
			return *(tn*)byteStream;
		}
		template <typename tn> tn pop()
		{
			tn val = *(tn*)byteStream;
			byteStream += sizeof(tn);
			length -= sizeof(tn);
			return val;
		}
		template <typename tn> bool assertPop(tn val)
		{
			if (!check(sizeof(tn)))
				return false;

			if (peek<tn>() != val)
				return false;

			pop<tn>();
			return true;
		}

		// error handling
		ErrorType lastError = noError;
		std::string stackTrace = "\n";
		void stackTraceEntry(const char* func, const char* line)
		{
			stackTrace = stackTrace + "  at " + func + ", line " + line + "\n";
		}
		bool logError(ErrorType error)
		{
			lastError = error;
			return false;
		}
		const char* lastErrorAsString()
		{
			static const char* const errorTypeToString[] =
			{
				"No error",
				"Unhandled grammar element",
				"End of stream reached at unexpected time",
				"Unexpected expression type",

				"Invalid character while parsing NameSeg",
				"Inconsistent buffer parameters detected",
				"Too many package initializers",

				"Inexistent namespace referenced",
				"Method called with incorrect number or arguments",
				"LocalObj used in non-runtime context",
				"ArgObj used in non-runtime context",
				"ArgObj out of range",
				"Index out of range error",
				"Function did not execute a return statement",

				"Non-error", // breakLoopError
				"Non-error", // returnFromFunctionError

				"Unkown Error",
			};
			return errorTypeToString[(uint)lastError];
		}

		// expression result
		AMLDataObject returnValue;
		bool returnFromFunction(const AMLDataObject& retVal)
		{
			returnValue = retVal;
			return true;
		}

		// debug ctx info
		std::ostream* output_stream;
		std::string tabulation = "";
		void indent() { tabulation += "  "; }
		void outdent() { if (tabulation.length() >= 2) tabulation.resize(tabulation.length() - 2); }
		std::ostream& debug_info(bool skipIndentation = false) { return skipIndentation ? *output_stream : *output_stream << tabulation; }
	};
}