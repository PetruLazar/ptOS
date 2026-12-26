#include "grammar.h"

using namespace std;

namespace AML
{
	namespace Grammar
	{
		namespace TermList
		{
			bool Parse(AMLContext &ctx)
			{
				while (ctx.length > 0)
				{
					AMLAssertPassthrough(TermObj::Parse(ctx), TermList::Parse);
				}

				return true;
			}
		}
		namespace TermObj
		{
			static constexpr OpCodeHandler possibleOpCodes[] =
			{
				// NameSpaceModifierObj
				{ DefAlias::opCode, DefAlias::Parse },
				{ DefName::opCode, DefName::Parse },
				{ DefScope::opCode, DefScope::Parse },

				// NamedObj
				{ DefCreateBitField::opCode, DefCreateBitField::Parse },
				{ DefCreateByteField::opCode, DefCreateFixedField::Parse<8> },
				{ DefCreateDWordField::opCode, DefCreateFixedField::Parse<32> },
				{ DefCreateQWordField::opCode, DefCreateFixedField::Parse<64> },
				{ DefCreateWordField::opCode, DefCreateFixedField::Parse<16> },
				{ DefExternal::opCode, DefExternal::Parse },
				{ DefMethod::opCode, DefMethod::Parse },

				// StatementOpcode
				{ DefBreak::opCode, DefBreak::Parse },
				{ DefBreakPoint::opCode, DefBreakPoint::Parse },
				{ DefContinue::opCode, DefContinue::Parse },
				{ DefIfElse::opCode, DefIfElse::Parse },
				{ DefNoop::opCode, DefNoop::Parse },
				{ DefNotify::opCode, DefNotify::Parse },
				{ DefReturn::opCode, DefReturn::Parse },
				{ DefWhile::opCode, DefWhile::Parse },
			};
			static constexpr OpCodeHandler possibleExtOpCodes[] =
			{
				// NamedObj
				{ DefOpRegion::extOpCode, DefOpRegion::Parse },
				{ DefCreateField::extOpCode, DefCreateField::Parse },
				{ DefPowerRes::extOpCode, DefPowerRes::Parse },
				{ DefThermalZone::extOpCode, DefThermalZone::Parse },
				{ DefField::extOpCode, DefField::Parse },
				{ DefDevice::extOpCode, DefDevice::Parse },
				{ DefProcessor::extOpCode, DefProcessor::Parse },
				{ DefBankField::extOpCode, DefBankField::Parse },
				{ DefDataRegion::extOpCode, DefDataRegion::Parse },
				{ DefMutex::extOpCode, DefMutex::Parse },

				// StatementOpcode
				{ DefFatal::extOpCode, DefFatal::Parse },
				{ DefRelease::extOpCode, DefRelease::Parse },
				{ DefReset::extOpCode, DefReset::Parse },
				{ DefSignal::extOpCode, DefSignal::Parse },
				{ DefSleep::extOpCode, DefSleep::Parse },
				{ DefStall::extOpCode, DefStall::Parse },
			};

			bool Parse(AMLContext &ctx)
			{
				AMLSwitchOpcodeOrFallback(possibleOpCodes, possibleExtOpCodes, ExpressionOpcode::Parse);
			}
		}
		namespace TermArg
		{
			bool Parse(AMLContext &ctx)
			{
				// check if LocalObj
				if (ctx.check(1) && LocalObj::OpcodeMatches(ctx.peek<byte>()))
					return LocalObj::Parse(ctx);

				// check if ArgObj
				if (ctx.check(1) && ArgObj::OpcodeMatches(ctx.peek<byte>()))
					return ArgObj::Parse(ctx);

				// check if DataObject
				if ((ctx.check(2) && DataObject::OpCodeMatches(ctx.peek<word>())) ||
					(ctx.check(1) && DataObject::OpCodeMatches(ctx.peek<byte>())))
					return DataObject::Parse(ctx);

				// fallback to ExpressionOpcode
				return ExpressionOpcode::Parse(ctx);
			}
		}
		namespace DefAlias
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefAlias::Parse);
			}
		}
		namespace DefName
		{
			bool Parse(AMLContext &ctx)
			{
				// NameString
				AMLDataObject name;
				AMLAssertPassthrough(NameString::Parse(ctx), DefName::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, DefName::Parse);
				name = ctx.returnValue;

				// DataRefObject
				AMLAssertPassthrough(DataRefObject::Parse(ctx), DefName::Parse);

				AMLAssertPassthrough(ctx.addNamespaceObject(name, new ACPIName(ctx.returnValue)), DefName::Parse);

				ctx.debug_info() << "Name (" << *name.readObject<string>() << ", [not implemented yet])\n";

				return true;
			}
		}
		namespace DefScope
		{
			bool Parse(AMLContext &ctx)
			{
				ull pkgLength;

				// enter sub-context
				ctx.createSubcontext();

				// pkgLength
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefScope::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefScope::Parse);
				pkgLength = ctx.returnValue.readInt64();

				ctx.limitSubcontext(pkgLength);

				// NameString
				AMLDataObject name;
				AMLAssertPassthrough(NameString::Parse(ctx), DefScope::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, DefScope::Parse);
				name = ctx.returnValue;

				ACPI::ACPINamedObject* oldScope = ctx.currentScope;
				ctx.currentScope = ctx.currentScope->get(*name.readObject<string>());
				AMLAssert(ctx.currentScope != nullptr, inexistentNamespaceError, DefScope::Parse);

				ctx.debug_info() << "Scope (" << *name.readObject<string>() << ") {\n";
				ctx.indent();

				// TermList
				AMLAssertPassthrough(TermList::Parse(ctx), DefScope::Parse);

				ctx.outdent();
				ctx.debug_info() << "}\n";
				ctx.popSubContext();

				ctx.currentScope = oldScope;

				return true;
			}
		}
		namespace DefBankField
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefBankField::Parse);
			}
		}
		namespace DefCreateBitField
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefCreateBitField::Parse);
			}
		}
		namespace DefCreateField
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefCreateField::Parse);
			}
		}
		namespace DefCreateFixedField
		{
			template <int bitLength>
			bool Parse(AMLContext &ctx)
			{
				// SourceBuff
				AMLAssertPassthrough(TermArg::Parse(ctx), DefCreateFixedField::Parse);
				AMLAssert(ctx.returnValue.getType() == bufferType, unexpectedExpressionTypeError, DefCreateFixedField::Parse);
				AMLDataObject buffer = ctx.returnValue;

				// ByteIndex
				AMLAssertPassthrough(TermArg::Parse(ctx), DefCreateFixedField::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unexpectedExpressionTypeError, DefCreateFixedField::Parse);
				uint byteIdx = ctx.returnValue.readInt64();

				// NameString
				AMLAssertPassthrough(NameString::Parse(ctx), DefCreateFixedField::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, DefCreateFixedField::Parse);

				ctx.addNamespaceObject(ctx.returnValue, new ACPIBufferField(
					buffer,
					byteIdx * 8,
					bitLength
				));

				return true;
			}
		}
		namespace DefDataRegion
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefDataRegion::Parse);
			}
		}
		namespace DefExternal
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefExternal::Parse);
			}
		}
		namespace DefOpRegion
		{
			bool Parse(AMLContext &ctx)
			{
				AMLDataObject name;
				ACPIOpRegion::RegionSpace regionSpace;
				ull regionOffset;
				ull regionLen;

				// NameString
				AMLAssertPassthrough(NameString::Parse(ctx), DefOpRegion::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, DefOpRegion::Parse);
				name = ctx.returnValue;

				// RegionSpace
				AMLAssert(ctx.check(1), endOfStreamError, DefOpRegion::Parse);
				regionSpace = (ACPIOpRegion::RegionSpace)ctx.pop<byte>();

				// RegionOffset => Integer
				AMLAssertPassthrough(TermArg::Parse(ctx), DefOpRegion::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefOpRegion::Parse);
				regionOffset = ctx.returnValue.readInt64();

				// RegionLen => Integer
				AMLAssertPassthrough(TermArg::Parse(ctx), DefOpRegion::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unexpectedExpressionTypeError, DefOpRegion::Parse);
				regionLen = ctx.returnValue.readInt64();

				switch (regionSpace)
				{
				case ACPIOpRegion::SystemMemory:
				case ACPIOpRegion::SystemIO:
				case ACPIOpRegion::PCI_Config:
				{
					AMLAssertPassthrough(ctx.addNamespaceObject(name, new ACPIOpRegion(regionSpace, regionOffset, regionLen)), DefOpRegion::Parse);
					break;
				}
				case ACPIOpRegion::EmbeddedControl:
				case ACPIOpRegion::SMBus:
				case ACPIOpRegion::SystemCMOS:
				case ACPIOpRegion::PciBarTarget:
				case ACPIOpRegion::IPMI:
				case ACPIOpRegion::GeneralPurposeIO:
				case ACPIOpRegion::GenericSerialBus:
				case ACPIOpRegion::PCC:
				default:
					// not yet supported
					break;
				}

				ctx.debug_info() << "OpRegion (" << *name.readObject<string>() << ", " << (uint)regionSpace << ", " << regionOffset << ", " << regionLen << ")\n";

				return true;
			}
		}
		namespace DefPowerRes
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefPowerRes::Parse);
			}
		}
		namespace DefThermalZone
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefThermalZone::Parse);
			}
		}
		namespace DefMethod
		{
			bool Parse(AMLContext &ctx)
			{
				ctx.createSubcontext();

				// PkgLength
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefMethod::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefMethod::Parse);
				ctx.limitSubcontext(ctx.returnValue.readInt64());

				// NameString
				AMLDataObject name;
				AMLAssertPassthrough(NameString::Parse(ctx), DefMethod::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, DefMethod::Parse);
				name = ctx.returnValue;

				// MethodFlags
				ACPIMethod::Flags flags;
				AMLAssert(ctx.check(1), endOfStreamError, DefMethod::Parse);
				flags.raw = ctx.pop<byte>();

				AMLAssertPassthrough(ctx.addNamespaceObject(name, new ACPIMethod(ctx.currentDefinitionBlockTable, ctx.byteStream, ctx.length, flags.raw)), DefMethod::Parse);

				ctx.debug_info() << "Method (" << *name.readObject<string>() << ", " << (uint)flags.raw << ") {\n";
				ctx.indent();

				// TermList
				// skip for now...
				ctx.debug_info() << ctx.length << " bytes...\n";
				ctx.advanceStream(ctx.length);

				ctx.popSubContext();
				ctx.outdent();
				ctx.debug_info() << "}\n";
				return true;
			}
		}
		namespace DefField
		{
			bool Parse(AMLContext &ctx)
			{
				// enter sub-context
				ctx.createSubcontext();

				// PkgLength
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefField::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefField::Parse);
				ctx.limitSubcontext(ctx.returnValue.readInt64());

				// NameString
				AMLAssertPassthrough(NameString::Parse(ctx), DefField::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, DefField::Parse);
				AMLDataObject name = ctx.returnValue;
				ACPIOpRegion* opRegion = (ACPIOpRegion*)ctx.currentScope->get(*name.readObject<string>(), ACPIOpRegion::opRegionType);
				AMLAssert(opRegion != nullptr, inexistentNamespaceError, DefField::Parse);

				// FieldFlags
				ACPIField::Flags flags;
				AMLAssert(ctx.check(1), endOfStreamError, DefField::Parse);
				flags.raw = ctx.pop<byte>();

				ctx.debug_info() << "Field (" << *name.readObject<string>() << ", " << (uint)flags.raw << ") {\n";
				ctx.indent();

				// prepare metadata
				if (flags.fields.lockRule == false)
				{
					ctx.fieldListMetadata.operationRegion = opRegion;
					ctx.fieldListMetadata.flags.raw = flags.raw;
					ctx.fieldListMetadata.bitOffset = 0;
				}
				else
				{
					// not supported yet...
				}

				// FieldList
				AMLAssertPassthrough(FieldList::Parse(ctx), DefField::Parse);

				ctx.outdent();
				ctx.debug_info() << "}\n";
				ctx.popSubContext();

				// cleanup metadata
				ctx.fieldListMetadata.operationRegion = nullptr;
				ctx.fieldListMetadata.flags.raw = 0;
				ctx.fieldListMetadata.bitOffset = 0;

				return true;
			}
		}
		namespace DefDevice
		{
			bool Parse(AMLContext &ctx)
			{
				ctx.createSubcontext();

				// PkgLength
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefDevice::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefDevice::Parse);
				ctx.limitSubcontext(ctx.returnValue.readInt64());

				// NameString
				AMLAssertPassthrough(NameString::Parse(ctx), DefDevice::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, DefDevice::Parse);
				AMLDataObject name = ctx.returnValue;

				ACPIDevice* device = new ACPIDevice();
				AMLAssertPassthrough(ctx.addNamespaceObject(name, device), DefDevice::Parse);
				ACPI::ACPINamedObject* oldScope = ctx.currentScope;
				ctx.currentScope = device;

				ctx.debug_info() << "Device (" << *name.readObject<string>() << ") {\n";
				ctx.indent();

				// TermList
				AMLAssertPassthrough(TermList::Parse(ctx), DefDevice::Parse);

				ctx.outdent();
				ctx.debug_info() << "}\n";
				ctx.popSubContext();

				ctx.currentScope = oldScope;

				return true;
			}
		}
		namespace DefProcessor
		{
			bool Parse(AMLContext &ctx)
			{
				// deprecated, parse as little data as possible and skip object

				// PkgLength
				ull pkgLength;
				ctx.createSubcontext();
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefProcessor::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefProcessor::Parse);
				ctx.limitSubcontext(ctx.returnValue.readInt64());

				ctx.debug_info() << "Processor {\n";
				ctx.indent();
				ctx.debug_info() << "Skipping " << ctx.length << " bytes...\n";
				ctx.outdent();
				ctx.debug_info() << "}\n";

				// NameString ProcID PblkAddr PblkLen TermList
				// skip all other info
				ctx.advanceStream(ctx.length);

				ctx.popSubContext();
				return true;
			}
		}
		namespace PkgLength
		{
			bool Parse(AMLContext &ctx)
			{
				uint value = 0;
				AMLAssert(ctx.check(1), endOfStreamError, PkgLength::Parse);
				byte leadByte = ctx.pop<byte>();
				uint additionalBytes = leadByte >> 6;

				AMLAssert(ctx.check(additionalBytes), endOfStreamError, PkgLength::Parse);
				
				if (additionalBytes)
				{
					int bitshift = 4;
					value = leadByte & 0x0f;
					do
					{
						value |= ctx.pop<byte>() << bitshift;
						bitshift += 8;
						additionalBytes--;
					} while (additionalBytes);
				}
				else
				{
					value = leadByte & 0x3f;
				}

				return ctx.returnFromFunction(AMLDataObject(value));
			}
		}
		namespace NameString
		{
			static constexpr byte rootchar = '\\';
			static constexpr byte prefixChar = '^';

			static constexpr byte nullChar = 0x00;
			static constexpr byte dualNamePrefix = 0x2e;
			static constexpr byte multiNamePrefix = 0x2f;

			bool AppendNameSegs(AMLContext &ctx, string& result, uint segCoung)
			{
				for (uint i = 0; i < segCoung; i++)
				{
					AMLAssertPassthrough(NameSeg::Parse(ctx), NameString::AppendNameSegs);
					AMLAssert(ctx.returnValue.getType() == stringType, unknownError, NameString::AppendNameSegs);
					result.append(*ctx.returnValue.readObject<string>());
				}
				return true;
			}
			bool Parse(AMLContext &ctx)
			{
				string retVal;

				if (ctx.assertPop<byte>(rootchar))
				{
					retVal.push_back(rootchar);
				}
				else while (ctx.assertPop<byte>(prefixChar))
				{
					retVal.push_back(prefixChar);
				}

				if (ctx.assertPop<byte>(dualNamePrefix))
				{
					// DualNamePath := DualNamePrefix NameSeg NameSeg
					AMLAssertPassthrough(AppendNameSegs(ctx, retVal, 2), NameString::Parse);
				}
				else if (ctx.assertPop<byte>(multiNamePrefix))
				{
					// MultiNamePath := MultiNamePrefix SegCount NameSeg(SegCount)
					AMLAssert(ctx.check(1), endOfStreamError, NameString::Parse);
					byte segCount = ctx.pop<byte>();
					AMLAssertPassthrough(AppendNameSegs(ctx, retVal, segCount), NameString::Parse);
				}
				else if (ctx.assertPop<byte>(nullChar))
				{
					// NullName
					// nothing else to append
				}
				else
				{
					// NameSeg
					AMLAssertPassthrough(AppendNameSegs(ctx, retVal, 1), NameString::Parse);
				}

				return ctx.returnFromFunction(AMLDataObject(new string(retVal)));
			}
		}
		namespace NameSeg
		{
			inline bool IsLeadNameChar(byte val) { return (val >= 'A' && val <= 'Z') || val == '_'; }
			inline bool IsNameChar(byte val) { return IsLeadNameChar(val) || (val >= '0' && val <= '9'); }

			bool Parse(AMLContext &ctx)
			{
				AMLAssert(ctx.check(4), endOfStreamError, NameSeg::Parse);

				AMLAssert(IsLeadNameChar(ctx.byteStream[0]), invalidCharacterInNameSegError, NameSeg::Parse);
				for (uint i = 1; i < 4; i++)
				{
					AMLAssert(IsNameChar(ctx.byteStream[i]), invalidCharacterInNameSegError, NameSeg::Parse);
				}

				string *retVal = new string((char*)ctx.byteStream, 4);
				ctx.advanceStream(4);
				return ctx.returnFromFunction(AMLDataObject(retVal));
			}
		}
		namespace LocalObj
		{
			bool ParseAsSimpleName(AMLContext &ctx)
			{
				AMLAssert(ctx.check(1), unknownError, LocalObj::ParseAsSimpleName);
				AMLAssert(ctx.runtime == true, nonRuntimeLocalUsageError, LocalObj::ParseAsSimpleName);

				byte opCode = ctx.pop<byte>();
				byte localIdx = opCode - opCodeBase;
				AMLAssert(localIdx < ctx.locals.getSize(), unknownError, LocalObj::ParseAsSimpleName);

				return ctx.returnFromFunction(ctx.locals[localIdx].getRef());
			}
			bool Parse(AMLContext &ctx)
			{
				AMLAssertPassthrough(ParseAsSimpleName(ctx), LocalObj::Parse);
				// AMLDataObject* obj;
				// AMLAssert(ctx.getReturnByReference(variableType, obj), unknownError, LocalObj::Parse);
				// AMLDataObject clonedObj = obj->clone();
				// return ctx.returnValue(clonedObj.type, clonedObj.valuePtr);
				return true;
			}
		}
		namespace ArgObj
		{
			bool ParseAsSimpleName(AMLContext &ctx)
			{
				AMLAssert(ctx.check(1), unknownError, ArgObj::ParseAsSimpleName);
				AMLAssert(ctx.runtime == true, nonRuntimeArgUsageError, ArgObj::ParseAsSimpleName);

				byte opCode = ctx.pop<byte>();
				byte argIdx = opCode - opCodeBase;
				AMLAssert(argIdx < ctx.args.getSize(), argOutOfRangeError, ArgObj::ParseAsSimpleName);

				return ctx.returnFromFunction(ctx.args[argIdx].getRef());
			}
			bool Parse(AMLContext &ctx)
			{
				AMLAssertPassthrough(ParseAsSimpleName(ctx), ArgObj::Parse);
				// AMLDataObject* obj;
				// AMLAssert(ctx.getReturnByReference(variableType, obj), unknownError, ArgObj::Parse);
				// AMLDataObject clonedObj = obj->clone();
				// return ctx.returnValue(clonedObj.type, clonedObj.valuePtr);
				return true;
			}
		}
		namespace ExpressionOpcode
		{
			static constexpr OpCodeHandler possibleOpCodes[] =
			{
				{ DefBuffer::opCode, DefBuffer::Parse },
				{ DefPackage::opCode, DefPackage::Parse },
				{ DefVarPackage::opCode, DefVarPackage::Parse },
				{ DefStore::opCode, DefStore::Parse },
				{ DefRefOf::opCode, DefRefOf::Parse },
				{ DefAdd::opCode, DefAdd::Parse },
				{ DefConcat::opCode, DefConcat::Parse },
				{ DefSubtract::opCode, DefSubtract::Parse },
				{ DefIncrement::opCode, DefIncrement::Parse },
				{ DefDecrement::opCode, DefDecrement::Parse },
				{ DefMultiply::opCode, DefMultiply::Parse },
				{ DefDivide::opCode, DefDivide::Parse },
				{ DefShiftLeft::opCode, DefShiftLeft::Parse },
				{ DefShiftRight::opCode, DefShiftRight::Parse },
				{ DefAnd::opCode, DefAnd::Parse },
				{ DefNand::opCode, DefNand::Parse },
				{ DefOr::opCode, DefOr::Parse },
				{ DefNor::opCode, DefNor::Parse },
				{ DefXor::opCode, DefXor::Parse },
				{ DefNot::opCode, DefNot::Parse },
				{ DefFindSetLeftBit::opCode, DefFindSetLeftBit::Parse },
				{ DefFindSetRightBit::opCode, DefFindSetRightBit::Parse },
				{ DefDerefOf::opCode, DefDerefOf::Parse },
				{ DefConcatRes::opCode, DefConcatRes::Parse },
				{ DefMod::opCode, DefMod::Parse },
				{ DefSizeOf::opCode, DefSizeOf::Parse },
				{ DefIndex::opCode, DefIndex::Parse },
				{ DefMatch::opCode, DefMatch::Parse },
				{ DefObjectType::opCode, DefObjectType::Parse },
				{ DefLand::opCode, DefLand::Parse },
				{ DefLor::opCode, DefLor::Parse },
				{ DefLnot::opCode, DefLnot::Parse },
				{ DefLequal::opCode, DefLequal::Parse },
				{ DefLgreater::opCode, DefLgreater::Parse },
				{ DefLless::opCode, DefLless::Parse },
				{ DefToBuffer::opCode, DefToBuffer::Parse },
				{ DefToDecimalString::opCode, DefToDecimalString::Parse },
				{ DefToHexString::opCode, DefToHexString::Parse },
				{ DefToInteger::opCode, DefToInteger::Parse },
				{ DefToString::opCode, DefToString::Parse },
				{ DefCopyObject::opCode, DefCopyObject::Parse },
				{ DefMid::opCode, DefMid::Parse },
			};
			static constexpr OpCodeHandler possibleExtOpCodes[] =
			{
				{ DefCondRefOf::extOpCode, DefCondRefOf::Parse },
				{ DefLoadTable::extOpCode, DefLoadTable::Parse },
				{ DefAcquire::extOpCode, DefAcquire::Parse },
				{ DefWait::extOpCode, DefWait::Parse },
				{ DefFromBCD::extOpCode, DefFromBCD::Parse },
				{ DefToBCD::extOpCode, DefToBCD::Parse },
				{ DefTimer::extOpCode, DefTimer::Parse },
			};
			bool Parse(AMLContext &ctx)
			{
				AMLSwitchOpcode(possibleOpCodes, possibleExtOpCodes);

				// no opcode match => MethodInvocation

				// NameString
				AMLAssertPassthrough(NameString::Parse(ctx), ExpressionOpcode::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, ExpressionOpcode::Parse);
				AMLDataObject name = ctx.returnValue;

				// get object details
				ACPI::ACPINamedObject* object = ctx.currentScope->get(*name.readObject<string>());

				AMLAssert(object != nullptr, inexistentNamespaceError, ExpressionOpcode::Parse);

				switch (object->GetScopeType())
				{
				case ACPI::ACPINamedObject::methodType:
				{
					// get method details
					ACPIMethod *method = (ACPIMethod*)object;

					// TermArgList
					ull argCount = method->flags.fields.argCount;
					vector<AMLDataObject> args(argCount);
					args.resize(argCount);
					for (int i = 0; i < argCount; i++)
					{
						// TermArg
						AMLAssertPassthrough(TermArg::Parse(ctx), ExpressionOpcode::Parse);
						args[i].assign(ctx.returnValue);
					}

					// call logic
					AMLContext subCtx(method, args);

					string methodPath;
					method->getFullPath(methodPath);
					bool result = TermList::Parse(subCtx);

					// string indentation = "";
					// method->DisplayContents(indentation);

					if (result == false && subCtx.lastError == returnFromFunctionRetCode)
					{
						result = true;
						subCtx.lastError = noError;
						subCtx.stackTrace = "";
					}
					else if (result == true)
					{
						subCtx.returnValue = AMLDataObject();
					}
					else
					{
						ctx.stackTrace += subCtx.stackTrace;
						ctx.byteStream = subCtx.byteStream; // so that the error location can be displayed
						AMLThrow(subCtx.lastError, ExpressionOpcode::Parse);
					}

					AMLDataObject retVal;
					retVal.assign(subCtx.returnValue);

					return ctx.returnFromFunction(retVal);
				}
				case ACPI::ACPINamedObject::fieldType:
				{
					// this is a Field, return it so that it can be read/written
					ACPIField* field = (ACPIField*)object;
					return ctx.returnFromFunction(AMLDataObject(field));
				}
				case ACPI::ACPINamedObject::nameType:
				{
					ACPIName* namedObj = (ACPIName*)object;
					return ctx.returnFromFunction(namedObj->object);
				}
				default:
					AMLThrow(unhandledElementError, ExpressionOpcode::Parse);
				}
			}
		}
		namespace DataObject
		{
			static constexpr OpCodeHandler possibleOpCodes[] =
			{
				{ DefPackage::opCode, DefPackage::Parse },
				{ DefVarPackage::opCode, DefVarPackage::Parse },
				{ ImmediateConst::bytePrefix, ImmediateConst::Parse<byte> },
				{ ImmediateConst::wordPrefix, ImmediateConst::Parse<word> },
				{ ImmediateConst::dwordPrefix, ImmediateConst::Parse<dword> },
				{ ImmediateConst::qwordPrefix, ImmediateConst::Parse<qword> },
				{ StringObj::opCode, StringObj::Parse },
				{ ConstObj::zeroOp, ConstObj::Parse<0> },
				{ ConstObj::oneOp, ConstObj::Parse<1> },
				{ ConstObj::onesOp, ConstObj::Parse<0xff> },
				{ DefBuffer::opCode, DefBuffer::Parse },
			};
			static constexpr OpCodeHandler possibleExtOpCodes[] =
			{
				{ RevisionOp::extOpCode, RevisionOp::Parse },
			};

			bool OpCodeMatches(byte opCode)
			{
				for (auto& opcodeHandler : possibleOpCodes)
				{
					if (opcodeHandler.opCode == opCode) return true;
				}
				return false;
			}
			bool OpCodeMatches(word extOpCode)
			{
				for (auto& opcodeHandler : possibleExtOpCodes)
				{
					if (opcodeHandler.opCode == extOpCode) return true;
				}
				return false;
			}
			bool Parse(AMLContext &ctx)
			{
				AMLSwitchOpcode(possibleOpCodes, possibleExtOpCodes);

				AMLThrow(unhandledElementError, DataObject::Parse);
			}
		}
		namespace DefBreak
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefBreak::Parse);
			}
		}
		namespace DefBreakPoint
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefBreakPoint::Parse);
			}
		}
		namespace DefContinue
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefContinue::Parse);
			}
		}
		namespace DefFatal
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefFatal::Parse);
			}
		}
		namespace DefIfElse
		{
			bool Parse(AMLContext &ctx)
			{
				// PkgLength
				ctx.createSubcontext();
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefIfElse::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefIfElse::Parse);
				ctx.limitSubcontext(ctx.returnValue.readInt64());

				// Predicate
				ull predicate;
				Operand::Evaluate(ctx, predicate);

				if (predicate != 0)
				{
					// TermList
					AMLAssertPassthrough(TermList::Parse(ctx), DefIfElse::Parse);

					ctx.popSubContext();

					// DefElse
					AMLAssertPassthrough(DefElse::Skip(ctx), DefIfElse::Parse);
				}
				else
				{
					// skip TermList
					ctx.advanceStream(ctx.length);

					ctx.popSubContext();

					// DefElse
					AMLAssertPassthrough(DefElse::Parse(ctx), DefIfElse::Parse);
				}

				return true;
			}
		}
		namespace DefElse
		{
			bool Parse(AMLContext &ctx)
			{
				// Nothing | <ElseOp PkgLength TermList>
				if (ctx.assertPop<byte>(opCode))
				{
					// PkgLength
					ctx.createSubcontext();
					AMLAssertPassthrough(PkgLength::Parse(ctx), DefElse::Parse);
					AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefElse::Parse);
					ctx.limitSubcontext(ctx.returnValue.readInt64());

					// TermList
					AMLAssertPassthrough(TermList::Parse(ctx), DefElse::Parse);

					ctx.popSubContext();
				}

				return true;
			}
			bool Skip(AMLContext &ctx)
			{
				// Nothing | <ElseOp PkgLength TermList>
				if (ctx.assertPop<byte>(opCode))
				{
					// PkgLength
					ctx.createSubcontext();
					AMLAssertPassthrough(PkgLength::Parse(ctx), DefElse::Parse);
					AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefElse::Parse);
					ctx.limitSubcontext(ctx.returnValue.readInt64());

					// TermList
					ctx.advanceStream(ctx.length);

					ctx.popSubContext();
				}

				return true;
			}
		}
		namespace DefNoop
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefNoop::Parse);
			}
		}
		namespace DefNotify
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefNotify::Parse);
			}
		}
		namespace DefRelease
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefRelease::Parse);
			}
		}
		namespace DefReset
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefReset::Parse);
			}
		}
		namespace DefReturn
		{
			bool Parse(AMLContext &ctx)
			{
				// ArgObject
				AMLAssertPassthrough(TermArg::Parse(ctx), DefReturn::Parse);

				AMLThrow(returnFromFunctionRetCode, DefReturn::Parse);
			}
		}
		namespace DefSignal
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefSignal::Parse);
			}
		}
		namespace DefSleep
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefSleep::Parse);
			}
		}
		namespace DefStall
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefStall::Parse);
			}
		}
		namespace DefWhile
		{
			bool Parse(AMLContext &ctx)
			{
				// PkgLength
				ctx.createSubcontext();
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefWhile::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefWhile::Parse);
				ctx.limitSubcontext(ctx.returnValue.readInt64());

				const byte* loopPosition = ctx.byteStream;
				while (true)
				{
					// Predicate
					AMLAssertPassthrough(TermArg::Parse(ctx), DefWhile::Parse);
					AMLAssert(ctx.returnValue.getType() == integerType, unexpectedExpressionTypeError, DefWhile::Parse);
					if (ctx.returnValue.readInt64() == 0)
					{
						ctx.advanceStream(ctx.length);
						break;
					}

					// TermList
					AMLLoopAssertPassthrough(TermList::Parse(ctx), DefWhile::Parse);

					// loop back to evaluating the predicate
					ctx.revertStream(ctx.byteStream - loopPosition);
				}

				ctx.popSubContext();
				return true;
			}
		}
		namespace DefBuffer
		{
			bool Parse(AMLContext &ctx)
			{
				// PkgLength
				ctx.createSubcontext();
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefBuffer::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefBuffer::Parse);
				ctx.limitSubcontext(ctx.returnValue.readInt64());

				// BufferSize
				AMLAssertPassthrough(TermArg::Parse(ctx), DefBuffer::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unexpectedExpressionTypeError, DefBuffer::Parse);
				ull bufferSize = ctx.returnValue.readInt64();

				// ByteList
				AMLAssert(ctx.length == bufferSize, inconsistentBufferParametersError, DefBuffer::Parse);
				vector<byte> *buffer = new vector<byte>(ctx.byteStream, bufferSize);
				ctx.advanceStream(bufferSize);

				ctx.popSubContext();
				return ctx.returnFromFunction(AMLDataObject(buffer));
			}
		}
		namespace DefPackage
		{
			bool Parse(AMLContext &ctx)
			{
				// PkgLength
				ctx.createSubcontext();
				AMLAssertPassthrough(PkgLength::Parse(ctx), DefPackage::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, DefPackage::Parse);
				ctx.limitSubcontext(ctx.returnValue.readInt64());

				// NumElements
				byte numElements;
				AMLAssert(ctx.check(1), endOfStreamError, DefPackage::Parse);
				numElements = ctx.pop<byte>();

				PackageObject *package = new PackageObject(numElements);

				// PackageElementList
				ull idx = 0;
				while (ctx.length > 0)
				{
					if (PackageElement::Parse(ctx) == false)
					{
						delete package;
						AMLTrace(DefPackage::Parse);
						return false;
					}
					if (idx >= numElements)
					{
						delete package;
						AMLThrow(tooManyPackageInitializersError, DefPackage::Parse);
					}
					package->at(idx++).assign(ctx.returnValue);
				}

				ctx.popSubContext();
				return ctx.returnFromFunction(AMLDataObject(package));
			}
		}
		namespace DefVarPackage
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefVarPackage::Parse);
			}
		}
		namespace DefStore
		{
			bool Parse(AMLContext &ctx)
			{
				// TermArg
				AMLAssertPassthrough(TermArg::Parse(ctx), DefStore::Parse);
				AMLDataObject obj = ctx.returnValue;

				// SuperName
				AMLAssertPassthrough(SuperName::Parse(ctx), DefStore::Parse);
				ctx.returnValue.assign(obj);
				return true;
			}
		}
		namespace DefAdd
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefAdd::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefAdd::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefAdd::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefAdd::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 + op2));
			}
		}
		namespace DefConcat
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefConcat::Parse);
			}
		}
		namespace DefSubtract
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefSubtract::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefSubtract::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefSubtract::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefSubtract::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 - op2));
			}
		}
		namespace DefIncrement
		{
			bool Parse(AMLContext &ctx)
			{
				// SuperName
				AMLAssertPassthrough(SuperName::Parse(ctx), DefIncrement::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unexpectedExpressionTypeError, DefIncrement::Parse);
				ctx.returnValue.assign(AMLDataObject(ctx.returnValue.readInt64() + 1));
				return true;
			}
		}
		namespace DefDecrement
		{
			bool Parse(AMLContext &ctx)
			{
				// SuperName
				AMLAssertPassthrough(SuperName::Parse(ctx), DefDecrement::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unexpectedExpressionTypeError, DefDecrement::Parse);
				ctx.returnValue.assign(AMLDataObject(ctx.returnValue.readInt64() - 1));
				return true;
			}
		}
		namespace DefMultiply
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefMultiply::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefMultiply::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefMultiply::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefMultiply::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 * op2));
			}
		}
		namespace DefDivide
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Dividend
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefDivide::Parse);

				// Divisor
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefDivide::Parse);

				// Remainder
				// Quotient

				AMLThrow(unhandledElementError, DefDivide::Parse);
			}
		}
		namespace DefShiftLeft
		{
			bool Parse(AMLContext &ctx)
			{
				ull op, shiftCount;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op), DefShiftLeft::Parse);

				// ShiftCount
				AMLAssertPassthrough(Operand::Evaluate(ctx, shiftCount), DefShiftLeft::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefShiftLeft::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefShiftLeft::Parse);

				return ctx.returnFromFunction(AMLDataObject(op << shiftCount));
			}
		}
		namespace DefShiftRight
		{
			bool Parse(AMLContext &ctx)
			{
				ull op, shiftCount;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op), DefShiftRight::Parse);

				// ShiftCount
				AMLAssertPassthrough(Operand::Evaluate(ctx, shiftCount), DefShiftRight::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefShiftRight::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefShiftRight::Parse);

				return ctx.returnFromFunction(AMLDataObject(op >> shiftCount));
			}
		}
		namespace DefAnd
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefAnd::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefAnd::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefAnd::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefAnd::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 & op2));
			}
		}
		namespace DefNand
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefNand::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefNand::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefNand::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefNand::Parse);

				return ctx.returnFromFunction(AMLDataObject(~(op1 & op2)));
			}
		}
		namespace DefOr
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefOr::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefOr::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefOr::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefOr::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 | op2));
			}
		}
		namespace DefNor
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefNor::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefNor::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefNor::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefNor::Parse);

				return ctx.returnFromFunction(AMLDataObject(~(op1 | op2)));
			}
		}
		namespace DefXor
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefXor::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefXor::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefXor::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefXor::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 ^ op2));
			}
		}
		namespace DefNot
		{
			bool Parse(AMLContext &ctx)
			{
				ull op;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op), DefXor::Parse);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefNot::Parse);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefNot::Parse);

				return ctx.returnFromFunction(AMLDataObject(~op));
			}
		}
		namespace DefFindSetLeftBit
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefFindSetLeftBit::Parse);
			}
		}
		namespace DefFindSetRightBit
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefFindSetRightBit::Parse);
			}
		}
		namespace DefConcatRes
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefConcatRes::Parse);
			}
		}
		namespace DefMod
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefMod::Parse);
			}
		}
		namespace DefSizeOf
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefSizeOf::Parse);
			}
		}
		namespace DefMatch
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefMatch::Parse);
			}
		}
		namespace DefObjectType
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefObjectType::Parse);
			}
		}
		namespace DefLand
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefLand::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefLand::Parse);

				return ctx.returnFromFunction(AMLDataObject((op1 != 0 && op2 != 0) ? 1 : 0));
			}
		}
		namespace DefLor
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefLor::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefLor::Parse);

				return ctx.returnFromFunction(AMLDataObject((op1 != 0 || op2 != 0) ? 1 : 0));
			}
		}
		namespace DefLnot
		{
			bool Parse(AMLContext &ctx)
			{
				ull op;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op), DefLnot::Parse);

				return ctx.returnFromFunction(AMLDataObject(op == 0 ? 1 : 0));
			}
		}
		namespace DefLequal
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefLequal::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefLequal::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 == op2 ? 1 : 0));
			}
		}
		namespace DefLgreater
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefLgreater::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefLgreater::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 > op2 ? 1 : 0));
			}
		}
		namespace DefLless
		{
			bool Parse(AMLContext &ctx)
			{
				ull op1, op2;

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op1), DefLless::Parse);

				// Operand
				AMLAssertPassthrough(Operand::Evaluate(ctx, op2), DefLless::Parse);

				return ctx.returnFromFunction(AMLDataObject(op1 < op2 ? 1 : 0));
			}
		}
		namespace DefToBuffer
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefToBuffer::Parse);
			}
		}
		namespace DefToDecimalString
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefToDecimalString::Parse);
			}
		}
		namespace DefToHexString
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefToHexString::Parse);
			}
		}
		namespace DefToInteger
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefToInteger::Parse);
			}
		}
		namespace DefToString
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefToString::Parse);
			}
		}
		namespace DefCopyObject
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefCopyObject::Parse);
			}
		}
		namespace DefMid
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefMid::Parse);
			}
		}
		namespace DefCondRefOf
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefCondRefOf::Parse);
			}
		}
		namespace DefLoadTable
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefLoadTable::Parse);
			}
		}
		namespace DefAcquire
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefAcquire::Parse);
			}
		}
		namespace DefWait
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefWait::Parse);
			}
		}
		namespace DefFromBCD
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefFromBCD::Parse);
			}
		}
		namespace DefToBCD
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefToBCD::Parse);
			}
		}
		namespace DefTimer
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefTimer::Parse);
			}
		}
		namespace ImmediateConst
		{
			template <typename tn>
			bool Parse(AMLContext &ctx)
			{
				AMLAssert(ctx.check(sizeof(tn)), endOfStreamError, ImmediateConst::Parse);
				return ctx.returnFromFunction(AMLDataObject(ctx.pop<tn>()));
			}
		}
		namespace StringObj
		{
			inline bool isAsciiChar(byte v) { return v >= 0x01 && v <= 0x7f; }
			bool Parse(AMLContext &ctx)
			{
				// AsciiCharList
				string *str = new string;
				while (ctx.check(1) && isAsciiChar(ctx.peek<byte>()))
				{
					str->push_back(ctx.pop<char>());
				}

				// NullChar
				ctx.returnFromFunction(AMLDataObject(str));
				AMLAssert(ctx.assertPop(NameString::nullChar), endOfStreamError, StringObj::Parse);
				
				return true;
			}
		}
		namespace ConstObj
		{
			template <ull val>
			bool Parse(AMLContext &ctx)
			{
				return ctx.returnFromFunction(AMLDataObject((int64_t)val));
			}

			template <>
			bool Parse<0xff>(AMLContext &ctx)
			{
				// OnesOp depends on the size of the word
				return ctx.returnFromFunction(AMLDataObject(
					(int64_t)(ctx.GetIntegerSize() == 4 ? (uint)(-1) : (ull)(-1))
				));
			}
		}
		namespace RevisionOp
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, RevisionOp::Parse);
			}
		}
		namespace FieldList
		{
			bool Parse(AMLContext &ctx)
			{
				while (ctx.length > 0)
				{
					AMLAssertPassthrough(FieldElement::Parse(ctx), FieldList::Parse);
				}

				return true;
			}
		}
		namespace FieldElement
		{
			static constexpr OpCodeHandler possibleOpCodes[] =
			{
				{ 0x00, ReservedField::Parse, },
				{ 0x01, AccessField::Parse, },
				{ 0x02, ConnectField::Parse, },
				{ 0x03, ExtendedAccessField::Parse, },
			};
			bool Parse(AMLContext &ctx)
			{
				AMLSwitchBasicOpcodeOrFallback(possibleOpCodes, NamedField::Parse);
			}
		}
		namespace NamedField
		{
			bool Parse(AMLContext &ctx)
			{
				// NameSeg
				AMLAssertPassthrough(NameSeg::Parse(ctx), NamedField::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, NamedField::Parse);
				ctx.debug_info() << "NamedField (" << *ctx.returnValue.readObject<string>() << ", ";
				AMLDataObject name = ctx.returnValue;

				// PkgLength
				AMLAssertPassthrough(PkgLength::Parse(ctx), NamedField::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, NamedField::Parse);
				ctx.debug_info(true) << ctx.returnValue.readInt64() << ")\n";

				if (ctx.fieldListMetadata.operationRegion != nullptr)
				{
					uint bitLen = ctx.returnValue.readInt64();
					bool isBuffer = (bitLen > ctx.GetIntegerSize() * 8);
					if (!isBuffer)
					{
						// only integer fields supported for now...
						ACPIField* field = new ACPIField(
							ctx.fieldListMetadata.operationRegion,
							ctx.fieldListMetadata.bitOffset,
							bitLen,
							ctx.fieldListMetadata.flags.raw,
							isBuffer
						);

						AMLAssertPassthrough(ctx.addNamespaceObject(name, field), DefField::Parse);
					}

					ctx.fieldListMetadata.bitOffset += bitLen;
				}

				return true;
			}
		}
		namespace ReservedField
		{
			bool Parse(AMLContext &ctx)
			{
				// PkgLength
				AMLAssertPassthrough(PkgLength::Parse(ctx), ReservedField::Parse);
				AMLAssert(ctx.returnValue.getType() == integerType, unknownError, ReservedField::Parse);

				if (ctx.fieldListMetadata.operationRegion != nullptr)
				{
					ctx.fieldListMetadata.bitOffset += ctx.returnValue.readInt64();
				}

				ctx.debug_info() << "ReservedField (" << ctx.returnValue.readInt64() << ")\n";

				return true;
			}
		}
		namespace AccessField
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, AccessField::Parse);
			}
		}
		namespace ExtendedAccessField
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, ExtendedAccessField::Parse);
			}
		}
		namespace ConnectField
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, ConnectField::Parse);
			}
		}
		namespace DataRefObject
		{
			bool Parse(AMLContext &ctx)
			{
				// try DataObject
				if ((ctx.check(1) && DataObject::OpCodeMatches(ctx.peek<byte>())) ||
					(ctx.check(2) && DataObject::OpCodeMatches(ctx.peek<word>())))
					return DataObject::Parse(ctx);

				// ObjectReference
				AMLThrow(unhandledElementError, DataRefObject:Parse);
			}
		}
		namespace PackageElement
		{
			bool Parse(AMLContext &ctx)
			{
				// PackageElement := DataRefObject | NameString
				// DataRefObject := DataObject | ObjectReference(N/A)

				bool isDataObject =
					(ctx.check(2) && DataObject::OpCodeMatches(ctx.peek<word>())) ||
					(ctx.check(1) && DataObject::OpCodeMatches(ctx.peek<byte>()))
				;

				if (isDataObject)
				{
					AMLAssertPassthrough(DataObject::Parse(ctx), PackageElement::Parse);
				}
				else
				{
					AMLAssertPassthrough(NameString::Parse(ctx), PackageElement::Parse);
				}

				return true; // simply leave the return value unchanged
			}
		}
		namespace DefMutex
		{
			bool Parse(AMLContext &ctx)
			{
				// NameString
				AMLAssertPassthrough(NameString::Parse(ctx), DefMutex::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, DefMutex::Parse);

				// SyncFlags
				byte syncFlags;
				AMLAssert(ctx.check(1), endOfStreamError, DefMutex::Parse);
				syncFlags = ctx.pop<byte>();

				ctx.debug_info() << "Mutex(" << *ctx.returnValue.readObject<string>() << ", " << syncFlags << "),\n";
				return true;
			}
		}
		namespace SuperName
		{
			static constexpr OpCodeHandler possibleOpCodes[] =
			{
				{ DefRefOf::opCode, DefRefOf::Parse },
				{ DefDerefOf::opCode, DefDerefOf::Parse },
				{ DefIndex::opCode, DefIndex::ParseAsReference },
				// UserTermObj ???
			};
			static constexpr OpCodeHandler possibleExtOpCodes[] =
			{
				{ DebugObj::extOpCode, DebugObj::Parse },
			};
			bool Parse(AMLContext &ctx)
			{
				AMLSwitchOpcodeOrFallback(possibleOpCodes, possibleExtOpCodes, SimpleName::Parse);
			}
		}
		namespace SimpleName
		{
			bool Parse(AMLContext &ctx)
			{
				// NameString | ArgObj | LocalObj

				if (ctx.check(1) && ArgObj::OpcodeMatches(ctx.peek<byte>()))
				{
					return ArgObj::ParseAsSimpleName(ctx);
				}
				if (ctx.check(1) && LocalObj::OpcodeMatches(ctx.peek<byte>()))
				{
					return LocalObj::ParseAsSimpleName(ctx);
				}

				// NameString
				AMLAssertPassthrough(NameString::Parse(ctx), SimpleName::Parse);
				AMLAssert(ctx.returnValue.getType() == stringType, unknownError, SimpleName::Parse);
				AMLDataObject name = ctx.returnValue;

				ACPI::ACPINamedObject* object = ctx.currentScope->get(*name.readObject<string>());

				AMLAssert(object != nullptr, inexistentNamespaceError, SimpleName::Parse);

				switch (object->GetScopeType())
				{
				case ACPI::ACPINamedObject::bufferSubFieldType:
				{
					ACPIBufferField* field = (ACPIBufferField*)object;
					return ctx.returnFromFunction(AMLDataObject(field));
				}
				default:
					AMLThrow(unhandledElementError, SimpleName::Parse);
				}
			}
		}
		namespace Target
		{
			bool Parse(AMLContext &ctx)
			{
				if (ctx.assertPop<byte>(0x00))
				{
					return ctx.returnFromFunction(AMLDataObject());
				}

				return SuperName::Parse(ctx);
			}
		}
		namespace DebugObj
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DebugObj::Parse);
			}
		}
		namespace DefRefOf
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefRefOf::Parse);
			}
		}
		namespace DefDerefOf
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, DefDerefOf::Parse);
			}
		}
		namespace DefIndex
		{
			bool ParseAsReference(AMLContext &ctx)
			{
				// BuffPkgStrObj
				AMLAssertPassthrough(SimpleName::Parse(ctx), DefIndex::ParseAsReference);
				AMLAssert(ctx.returnValue.getType() == packageType, unexpectedExpressionTypeError, DefIndex::ParseAsReference);
				AMLDataObject obj = ctx.returnValue;

				// IndexValue
				ull idx;
				AMLAssertPassthrough(Operand::Evaluate(ctx, idx), DefIndex::ParseAsReference);

				// Target
				AMLAssertPassthrough(Target::Parse(ctx), DefIndex::ParseAsReference);
				AMLAssert(ctx.returnValue.getTrueType() == voidType, unknownError, DefIndex::ParseAsReference);

				PackageObject* pkg = obj.readObject<PackageObject>();
				AMLAssert(idx < pkg->getSize(), indexOutOfRangeError, DefIndex::ParseAsReference);

				return ctx.returnFromFunction(pkg->at(idx).getRef());
			}
			bool Parse(AMLContext &ctx)
			{
				// BuffPkgStrObj

				// IndexValue

				// Target

				AMLThrow(unhandledElementError, DefIndex::Parse);
			}
		}
		namespace UserTermObj
		{
			bool Parse(AMLContext &ctx)
			{
				AMLThrow(unhandledElementError, UserTermObj::Parse);
			}
		}

		namespace Operand
		{
			bool Evaluate(AMLContext &ctx, ull &result)
			{
				AMLAssertPassthrough(TermArg::Parse(ctx), Operand::Evaluate);
				AMLAssert(ctx.returnValue.getType() == integerType, unexpectedExpressionTypeError, Operand::Evaluate);
				result = ctx.returnValue.readInt64();
				return true;
			}
		}
	}
}