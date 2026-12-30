#pragma once
#include <types.h>

namespace APIC
{
	enum Polarity : uint
	{
		activeHigh,
		activeLow
	};
	enum TriggerMode : uint
	{
		edgeTriggered,
		levelTriggered
	};

	class IOAPIC
	{
		volatile uint* base;
		uint irqBase;

	public:
		enum DeliveryMode : uint
		{
			fixed,
			lowestPrio,
			SMI,
			NMI = 4,
			INIT,
			ExtINT = 7
		};
		enum DestinationMode : uint
		{
			physical,
			logical
		};

		union IOAPICID
		{
			uint raw;
			struct
			{
			private:
				uint res1 : 24;
			public:
				uint id : 4;
			private:
				uint res2 : 4;
			} fields;
		};
		union IOAPICVER
		{
			uint raw;
			struct
			{
				uint ver : 8;
			private:
				uint res1 : 8;
			public:
				uint maxRedirEntry : 8;
			private:
				uint res2 : 8;
			} fields;
		};
		union IOAPICARB
		{
			uint raw;
			struct
			{
			private:
				uint res1 : 24;
			public:
				uint arb : 4;
			private:
				uint res2 : 4;
			} fields;
		};
		union IOREDTBL
		{
			uint raw[2];
			struct
			{
				uint vector : 8;
				DeliveryMode deliveryMode : 3;
				DestinationMode destinationMode : 1;
				uint deliveryStatus : 1;
				Polarity pinPolarity : 1;
				uint remoteIRR : 1;
				TriggerMode triggerMode : 1;
				uint mask : 1;
			private:
				uint reserved1 : 15;
				uint reserved2 : 24;
			public:
				uint destination : 8;
			} fields;
		};

		inline IOAPIC(void* addr, uint irqBase) : base((volatile uint*)addr), irqBase(irqBase) {}

		inline void* GetBase() { return (void*)base; }
		inline uint GetIRQBase() { return irqBase; }

		inline IOAPICID ReadIOAPICID()
		{
			base[0] = 0;
			IOAPICID retVal;
			retVal.raw = base[4];
			return retVal;
		}
		inline void WriteIOAPICID(IOAPICID val)
		{
			base[0] = 0;
			base[4] = val.raw;
		}
		inline IOAPICVER ReadIOAPICVER()
		{
			base[0] = 1;
			IOAPICVER retVal;
			retVal.raw = base[4];
			return retVal;
		}
		inline void WriteIOAPICVER(IOAPICVER val)
		{
			base[0] = 1;
			base[4] = val.raw;
		}
		inline IOAPICARB ReadIOAPICARB()
		{
			base[0] = 2;
			IOAPICARB retVal;
			retVal.raw = base[4];
			return retVal;
		}
		inline void WriteIOAPICARB(IOAPICARB val)
		{
			base[0] = 2;
			base[4] = val.raw;
		}

		inline IOREDTBL ReadIORedTbl(uint idx)
		{
			base[0] = 0x10 + 2 * idx;
			IOREDTBL retVal;
			retVal.raw[0] = base[4];
			base[0] = 0x11 + 2 * idx;
			retVal.raw[1] = base[4];
			return retVal;
		}
		inline void WriteIORedTbl(uint idx, IOREDTBL val)
		{
			base[0] = 0x10 + 2 * idx;
			base[4] = val.raw[0];
			base[0] = 0x11 + 2 * idx;
			base[4] = val.raw[1];
		}
	};
}