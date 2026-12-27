#pragma once
#include "../acpiinternal.h"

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
	enum ErrorType
	{
		// general errors
		noError,
		unhandledElementError,
		endOfStreamError,
		unexpectedExpressionTypeError,

		// format errors
		invalidCharacterInNameSegError,
		inconsistentBufferParametersError,
		tooManyPackageInitializersError,

		// runtime errors
		inexistentNamespaceError,
		incorrectArgCountError,
		nonRuntimeLocalUsageError,
		nonRuntimeArgUsageError,
		argOutOfRangeError,
		indexOutOfRangeError,
		noReturnStatementError,

		// non-errors
		breakLoopRetCode,
		returnFromFunctionRetCode,

		unknownError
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

			this->currentScope = ACPI::GetRootNamespace();
		}
		AMLContext(ACPI::ACPIMethod* method, const std::vector<AMLDataObject> &args)
		{
			currentDefinitionBlockTable = method->currentDefinitionBlockTable;
			byteStream = method->methodStart;
			length = method->methodLen;
			runtime = true;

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
			ACPI::ACPIOpRegion* operationRegion;
			uint bitOffset;
			ACPI::ACPIField::Flags flags;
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
	};
}