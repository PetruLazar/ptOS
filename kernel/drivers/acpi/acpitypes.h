#pragma once
#include <vector.h>

namespace ACPI
{
	struct PCIInterruptTableEntry
	{
		void* interruptLinkDevice;
		dword sourceIdx;
		word device;
		enum PCIInterruptPin : byte
		{
			INTA,
			INTB,
			INTC,
			INTD,
		} pin;
	};

	typedef std::vector<byte> ResourceBuffer;
	typedef std::vector<PCIInterruptTableEntry> PCIInterruptTable;

	class Resource
	{
	protected:
		byte header;

	public:
		enum Type : byte
		{
			smallResource,
			largeResource
		};
		enum Name : byte
		{
			IRQ = 0x04,
			DMA,
			StartDependentFn,
			EndDependentFn,
			IOPort,
			FixedLocationIOPort,
			FixedDMA,
			VendorDefinedSmall = 0x0e,
			EndTag,

			MemoryRange24bit = 0x81,
			GenericRegister,
			VendorDefinedLarge = 0x84,
			MemoryRange32bit,
			FixedMemoryRange32bit,
			AddressSpaceResource,
			WordAddressSpace,
			ExtendedInterrupt,
			QWordAddressSpace,
			ExtendedAddressSpace,
			GPIOConnection,
			PinFunction,
			GenericSerialBusConnection,
			PinConfiguration,
			PinGroup,
			PinGroupFunction,
			PinGroupConfiguration,
		};

		inline Type type() const { return (Type)(header >> 7); }
	};

	class SmallResource : public Resource
	{
	public:
		Name name() const { return (Name)((header >> 3) & 0xf); }
		inline uint length() const { return header & 0x7; }
		inline uint totalLength() const { return length() + 1; }

	};
	class LargeResource : public Resource
	{
	public:
		UnalignedField<word> len;

		Name name() const { return (Name)header; }
		inline uint length() const { return (word const&)len; }
		inline uint totalLength() const { return length() + 3; }

	};
	class AnyResource : public Resource
	{
	public:
		inline Name name() const
		{
			if (type() == smallResource) return ((SmallResource*)this)->name();

			return ((LargeResource*)this)->name();
		}
		inline uint length() const
		{
			if (type() == smallResource) return ((SmallResource*)this)->length();

			return ((LargeResource*)this)->length();
		}
		inline uint totalLength() const
		{
			if (type() == smallResource) return ((SmallResource*)this)->totalLength();

			return ((LargeResource*)this)->totalLength();
		}

		inline bool valid(ull maxLen) const
		{
			if (sizeof(SmallResource) > maxLen) return false;

			if (type() == smallResource)
			{
				return (
					((SmallResource*)this)->totalLength() <= maxLen &&
					((SmallResource*)this)->name() != EndTag
				);
			}

			return (
				sizeof(LargeResource) <= maxLen &&
				((LargeResource*)this)->totalLength() <= maxLen
			);
		}
	};

	class EndTagResource : public SmallResource
	{
	public:
		byte checksum;

		inline bool valid(ull maxLen) const
		{
			return (
				maxLen == sizeof(EndTagResource) &&
				type() == smallResource &&
				totalLength() == sizeof(EndTagResource) &&
				name() == EndTag
			);
		}
	};
	class InterruptResource : public LargeResource
	{
	public:
		enum Mode : byte
		{
			levelTriggered,
			edgeTriggered
		};
		enum Polarity : byte
		{
			activeHigh,
			activeLow
		};

		byte consumer : 1;
		Mode mode : 1;
		Polarity polarity : 1;
		byte shared : 1;
		byte wakeCapable : 1;
		byte reserved : 3;
		byte intCount;

	private:
		byte INTS[0];

	public:
		uint& INT(uint nr) { return ((uint*)&INTS)[nr]; }

		inline bool valid(ull maxLen) const
		{
			return (
				sizeof(InterruptResource) <= maxLen &&
				type() == largeResource &&
				totalLength() == sizeof(InterruptResource) + 4 * intCount &&
				name() == ExtendedInterrupt
			);
		}
	};

	class ResourceExtractor
	{
		ResourceBuffer* buffer;
		word currIdx;
		word bytesLeft;
		enum Status : byte
		{
			none,
			success,
			error
		} status; // bit 0 - error, bit

	public:
		inline ResourceExtractor(ResourceBuffer& buffer) : buffer(&buffer), currIdx(0), bytesLeft(buffer.getSize()), status(none) {}

		template <class T>
		inline T* Get()
		{
			if (status != none) return nullptr;

			T* ptr = (T*)&buffer->at(currIdx);

			if (ptr->valid(bytesLeft))
			{
				word len = ptr->totalLength();
				currIdx += len;
				bytesLeft -= len;
				return ptr;
			}

			EndTagResource* end = (EndTagResource*)&buffer->at(currIdx);

			if (end->valid(bytesLeft))
			{
				status = success;
				return nullptr;
			}

			if (bytesLeft < 2) status = error;

			return nullptr;
		}

		inline bool fin() const { return status != none; }
		inline bool fin_success() const { return status == success; }
		inline bool fin_error() const { return status == error; }
	};

	template <>
	inline EndTagResource* ResourceExtractor::Get<EndTagResource>()
	{
		if (status != success) return nullptr;

		return (EndTagResource*)&buffer[currIdx];
	}
}