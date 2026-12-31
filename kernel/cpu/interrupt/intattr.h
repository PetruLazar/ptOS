#pragma once
#include <types.h>

namespace IRQ
{
	struct IRQAttributes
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

		Polarity polarity : 1;
		TriggerMode triggerMode : 1;
	};
}