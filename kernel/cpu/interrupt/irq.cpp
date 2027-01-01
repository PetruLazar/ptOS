#include "irq.h"
#include "controller/apic.h"
#include "controller/pic.h"
#include "pit.h"
#include <vector.h>
#include "../../utils/isriostream.h"
#include "../../core/sys.h"
#include "../../utils/time.h"
#include "../../debug/verbose.h"
#include "../../drivers/acpi/acpi.h"

using namespace std;

namespace IRQ
{
	constexpr int pic_irqOffset = 0x20;
	constexpr int ioapic_irqoffset = 0x80;

	vector<IrqHandler> *legacyIrqHandlers;
	vector<IrqHandler> *irqHandlers;

	void Initialize()
	{
		// init pic
		VERBOSE_LOG("Initializing PIC...\n");
		PIC::Initialize(pic_irqOffset);
		if (APIC::DetectPresence())
		{
			VERBOSE_LOG("Switching from APIC to PIC...\n");
			PIC::Disable();
			APIC::Initialize(ioapic_irqoffset);

			// init irqHandler list
			irqHandlers = new vector<IrqHandler>[24];
		}
		else
		{
			VERBOSE_LOG("Initializing PIT...\n");
			Time::SelectTimer(Time::TimerSource::PIT);
			PIT::ConfigureChannel(PIT::SelectChannel::channel0, PIT::OperatingMode::rateGenerator, 1000 / ms_per_timeint);

			// init irqHandler list
			legacyIrqHandlers = new vector<IrqHandler>[16];
		}

	}
	void CleanUp()
	{
		APIC::CleanUp();

		if (irqHandlers != nullptr)
			delete[] irqHandlers;
		else
			delete[] legacyIrqHandlers;
	}

	extern "C" void irqHandler(registers_t &regs, qword irq_no, bool spurious)
	{
		if (irq_no != 0 &&
			irq_no != 1 &&
			irq_no != 11)
		{
			isrcout << (spurious ? "SIRQ: " : "IRQ: ") << irq_no << '\n';
		}

		for (auto handler : legacyIrqHandlers[irq_no])
			handler(regs);

		PIC::EndOfInterrupt(irq_no);
	}
	extern "C" void irqApicHandler(registers_t &regs, qword irq_no)
	{
		if (irq_no != 1 &&
			irq_no != 2 &&
			irq_no != 11)
		{
			isrcout << "APIC INT " << irq_no << '\n';
		}

		if (irq_no == 254)
		{
			isrcout << "LINT#1 NMI\n";
			System::blueScreen();
		}
		else if (irq_no == 255)
		{
			isrcout << "Spurious interrupt.\n";
		}

		for (auto handler : irqHandlers[irq_no]) 
			handler(regs);

		APIC::EndOfInterrupt();
	}

	void registerPCIIrqHandler(byte irq_no, IRQAttributes attributes, IrqHandler handler)
	{
		if (irqHandlers != nullptr)
		{
			// use APIC
			disableInterrupts();
			irqHandlers[irq_no].push_back(handler);
			APIC::EnableIOAPICIRQ(irq_no, attributes);
			enableInterrupts();
		}
		else
		{
			// do nothing, cannot get IRQ_NO from here... PCI interrupt line is needed
		}
	}
	void registerLegacyIrqHandler(byte irq_no, IrqHandler handler)
	{
		if (irqHandlers)
		{
			// APIC usage requires redirection entries
			IRQAttributes attr;
			if (ACPI::MADT::GetInterruptSourceOverride(irq_no, irq_no, attr) == false)
			{
				attr.triggerMode = IRQAttributes::edgeTriggered;
				attr.polarity = IRQAttributes::activeLow;
			}
			
			disableInterrupts();
			irqHandlers[irq_no].push_back(handler);
			APIC::EnableIOAPICIRQ(irq_no, attr);
			enableInterrupts();
		}
		else
		{
			disableInterrupts();
			legacyIrqHandlers[irq_no].push_back(handler);
			enableInterrupts();
		}

	}
	/*void unregisterPCIIrqHandler(byte irq_no, IRQAttributes attributes, IrqHandler handler)
	{
		if (irqHandlers != nullptr)
		{
			// use APIC

		}
		else
		{
			// do nothing, cannot get IRQ_NO from here... PCI interrupt line is needed
		}
	}
	void unregisterLegacyIrqHandler(byte irq_no, IrqHandler handler)
	{
		// look for redirection entries
		
		disableInterrupts();
		auto &vec = legacyIrqHandlers[irq_no];
		auto len = vec.getSize();
		for (ull i = 0; i < len; i++)
		{
			if (vec[i] == handler)
			{
				vec.erase(i);
				break;
			}
		}
		enableInterrupts();
	}*/
}