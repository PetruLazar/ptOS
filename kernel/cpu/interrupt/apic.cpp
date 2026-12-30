#include "apic.h"
#include "../../core/paging.h"
#include "../../core/mem.h"
#include "../../core/sys.h"
#include "../../utils/isriostream.h"
#include "../../drivers/acpi/acpi.h"
#include "pit.h"
#include "irq.h"
#include "../../utils/time.h"

namespace APIC
{
	class LocalAPIC
	{
	public:
		union LVTEntry
		{
			dword raw;
			struct
			{
				dword vector : 8;
			private:
				dword res1 : 2;
			public:
				dword nmi : 1;
			private:
				dword res2 : 1;
			public:
				dword pending : 1;
				Polarity polarity : 1;
				dword IRR : 1;
				TriggerMode triggereMode : 1;
				dword mask : 1;
			private:
				dword res3 : 15;
			} fields;
		};

		template <class T>
		class Register
		{
		public:
			T value;
		private:
			byte reserved[0xc];
		};

	private:
		Register<dword> reserved1[2];

	public:
		Register<dword> localAPICID;
		Register<dword> localAPICRVersion;

	private:
		Register<dword> reserved2[4];

	public:
		Register<dword> taskPriorityRegister;
		Register<dword> arbitrationProrityRegister;
		Register<dword> processorPriorityRegister;
		Register<dword> EOIRegister;
		Register<dword> remoteReadRegister;
		Register<dword> logicalDestinationRegister;
		Register<dword> destinationFormatRegister;
		Register<dword> spuriousInterruptVectorRegister;
		Register<dword> inServiceRegister[8];
		Register<dword> triggerModeRegister[8];
		Register<dword> interruptRequestRegister[8];
		Register<dword> errorStatusRegister;

	private:
		Register<dword> reserved3[6];

	public:
		Register<dword> LVT_CMCI;
		Register<dword> interruptCommandRegister[2];
		Register<dword> LVT_timerRegister;
		Register<dword> LVT_thermalSensorRegister;
		Register<dword> LVT_performanceMonitoringCountersRegister;
		Register<LVTEntry> LVT_LINT0Register;
		Register<LVTEntry> LVT_LINT1Register;
		Register<dword> LVT_errorRegister;
		Register<dword> initialTimerCountRegister;
		Register<dword> currentTimerCountRegister;

	private:
		Register<dword> reserved4[4];

	public:
		Register<dword> divideTimerConfigurationRegister;

	private:
		Register<dword> reserved5[1];
	};

	volatile LocalAPIC* localAPIC;
	std::vector<IOAPIC*> *ioapics = nullptr;

	void Initialize(byte irqOffset)
	{
		// get APIC base
		localAPIC = (volatile LocalAPIC*)(read_msr64(0x1b) & PageEntry::addressMask_4kb);

		// map APIC registers
		PageMapLevel4 &current = PageMapLevel4::getCurrent();
		void *pageSpace;
		dword *pageAllocationMap;
		Memory::GetPageSpace(pageSpace, pageAllocationMap);
		if (!current.mapRegion(pageSpace, *pageAllocationMap, (qword)localAPIC, (qword)localAPIC, 0x1000, PageEntry::EntryAttributes(PageEntry::writeAccessBit | PageEntry::pageWriteThroughBit | PageEntry::pageCacheDisable)))
		{
			// handle error case
			System::blueScreen();
		}

		if (localAPIC->localAPICID.value == 0)
		{
			// boot core, configure I/O APICS
			ioapics = new std::vector<IOAPIC*>;
			ACPI::MADT::GetIOAPICList(*ioapics);

			for (auto ptr : *ioapics)
			{
				if (!current.mapRegion(pageSpace, *pageAllocationMap, (qword)ptr->GetBase(), (qword)ptr->GetBase(), 0x1000, PageEntry::EntryAttributes(PageEntry::writeAccessBit | PageEntry::pageWriteThroughBit | PageEntry::pageCacheDisable)))
				{
					// handle error case
					System::blueScreen();
				}

				for (int i = 0; i < ptr->ReadIOAPICVER().fields.maxRedirEntry + 1; i++)
				{
					uint totalIrqNr = ptr->GetIRQBase() + i;
					if (totalIrqNr < 16)
					{
						IOAPIC::IOREDTBL entry;
						entry.fields.vector = irqOffset + totalIrqNr;
						entry.fields.deliveryMode = IOAPIC::fixed;
						entry.fields.destinationMode = IOAPIC::physical;
						entry.fields.pinPolarity = activeHigh;
						if (totalIrqNr == 5 || totalIrqNr == 9 || totalIrqNr == 10 || totalIrqNr == 11)
							entry.fields.triggerMode = levelTriggered;
						else
							entry.fields.triggerMode = edgeTriggered;
						entry.fields.mask = 0;
						// if (totalIrqNr == 9)
						// 	entry.fields.mask = 0;
						// else
						// 	entry.fields.mask = 1;
						entry.fields.destination = 0;
						ptr->WriteIORedTbl(i, entry);

						// entry = ptr->ReadIORedTbl(i);
						// std::isrcout << "IOAPIC IRQ " << totalIrqNr << " is " << *(void**)&entry.raw[0] << '\n';
						// std::isrcout << "entry.fields.vector = " << entry.fields.vector << "\n"
						// 	"entry.fields.deliveryMode = " << entry.fields.deliveryMode << "\n"
						// 	"entry.fields.destinationMode = " << entry.fields.destinationMode << "\n"
						// 	"entry.fields.pinPolarity = " << entry.fields.pinPolarity << "\n"
						// 	"entry.fields.triggerMode = " << entry.fields.triggerMode << "\n"
						// 	"entry.fields.mask = " << entry.fields.mask << "\n"
						// 	"entry.fields.destination = " << entry.fields.destination << "\n";
					}
				}
			}

			// keyboard : irq 1
			// AHCI controller : irq 11
		}

		LocalAPIC::LVTEntry lint, tmr;
		lint.fields.vector = 0xfe;
		lint.fields.nmi = 1;
		lint.fields.polarity = activeHigh;
		lint.fields.IRR = 0;
		lint.fields.triggereMode = levelTriggered;
		lint.fields.mask = 1;
		tmr.fields.vector = 0xf0;
		tmr.fields.nmi = 0;
		tmr.fields.polarity = (Polarity)0;
		tmr.fields.IRR = 0;
		tmr.fields.triggereMode = (TriggerMode)0;
		tmr.fields.mask = 1;

		localAPIC->spuriousInterruptVectorRegister.value = 0x1ff;
		localAPIC->LVT_LINT0Register.value.raw = lint.raw;
		lint.fields.mask = 0;
		localAPIC->LVT_LINT1Register.value.raw = lint.raw;
		localAPIC->LVT_timerRegister.value = tmr.raw;
		// interrupts needed to be moved from PIC to APIC:
		// timer : irq 0 (LAPIC timer)
		// spurious interrupt
		// two lint

		// temporarily fall back to legacy PIC so code can be developed further
		PIT::ConfigureChannel(PIT::SelectChannel::channel0, PIT::OperatingMode::rateGenerator, 1000 / IRQ::ms_per_timeint);
		Time::SelectTimer(Time::TimerSource::PIT);
	}
	void CleanUp()
	{
		if (ioapics != nullptr)
		{
			for (auto ptr : *ioapics)
				delete ptr;
			delete ioapics;
		}
	}

	void EndOfInterrupt()
	{
		localAPIC->EOIRegister.value = 0;
	}
}