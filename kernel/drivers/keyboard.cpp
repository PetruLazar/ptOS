#include "keyboard.h"
#include "keymap.h"
#include "../cpu/interrupt/irq.h"
#include "../utils/isriostream.h"
#include "../core/sys.h"
#include "../core/scheduler/scheduler.h"

using namespace std;

namespace Keyboard
{
	static constexpr int dataPort = 0x60,
						 statusPort = 0x64,
						 cmdPort = 0x64;

	class KeyboardDriverRequest
	{
	public:
		Thread *blockedThread;
		enum EventType : byte
		{
			any,
			pressed,
			released
		} eventRequested;
		enum ValueType : byte
		{
			event,
			character
		} valueRequested;

		KeyboardDriverRequest(Thread *blockedThread, EventType eventRequested, ValueType valueRequested)
			: blockedThread(blockedThread), eventRequested(eventRequested), valueRequested(valueRequested) {}
		KeyboardDriverRequest() {}
	};

	bool expectingCommandResult = false,
		 sendDataNext;
	byte queueStart = 0, queueEnd = 0;
	ModKeys currModKeys;
	word lastCommand;
	KeyEvent *eventQueue;
	Thread *keyboardDriverThread;
	std::vector<KeyboardDriverRequest> *requests;

	void EventListener(registers_t &);

	void Initialize()
	{
		// initialize driver state
		currModKeys.set(ModKeys::numLock);

		// initialize event queue
		eventQueue = new KeyEvent[256];
		if (eventQueue == nullptr)
		{
			isrcout << "Failed to allocate keyboard buffer\n";
			System::blueScreen();
		}

		// initialize keyboard driver thread
		// for now, use main kernel thread as keyboard thread
		keyboardDriverThread = Scheduler::getCurrentThread();

		// initialize request queue for threads that will be blocking on this driver
		requests = new std::vector<KeyboardDriverRequest>(4);

		// register IRQ handler
		IRQ::registerLegacyIrqHandler(1, EventListener);
	}
	void CleanUp()
	{
		delete[] eventQueue;
		delete requests;
	}

	void waitForWrite()
	{
		byte status;
		do
		{
			status = inb(statusPort);
		} while (status & 0b10 != 0);
	}

	void insertEvent(registers_t &regs, const KeyEvent &event)
	{
		eventQueue[queueEnd++] = event;

		// check if any thread waiting for an event needs to be unblocked
		if (requests->getSize() == 0)
			return; // no threads waiting for a KeyEvent

		KeyboardDriverRequest &req = requests->at(0);
		KeyEvent *returnValue = (KeyEvent *)&req.blockedThread->getRegs().rax;
		*returnValue = eventQueue[queueStart++]; // threads waiting, immediately dequeue event
		if (req.eventRequested == KeyboardDriverRequest::any ||
			(req.eventRequested == KeyboardDriverRequest::pressed) == returnValue->isPressed())
		{
			// unblock thread
			// update return value if needed
			if (req.valueRequested == KeyboardDriverRequest::character)
				req.blockedThread->getRegs().rax = returnValue->getChar();

			// call scheduler
			Scheduler::unblockThread(regs, keyboardDriverThread, req.blockedThread);

			// dequeue request
			requests->erase(0);
		}
	}

	void EventListener(registers_t &regs)
	{
		static bool extendedScancode = false;
		byte scanCode = inb(dataPort);

		if (expectingCommandResult)
		{
			switch ((Response)scanCode)
			{
			case Response::error1:
			case Response::error2:
			case Response::selfTestFailed:
				expectingCommandResult = false;
				break;
			case Response::selfTestPassed:
			case Response::echo:
				break;
			case Response::ack:
				if (sendDataNext)
					sendCommand();
				else
					expectingCommandResult = false;
				break;
			case Response::resend:
				if (sendDataNext)
					sendCommand((Command)(lastCommand & 0xff), lastCommand >> 8);
				else
					sendCommand();
				break;
			}
		}
		else
		{
			if (scanCode == 0xe0)
				extendedScancode = true;
			else
			{
				if (!checkFullQueue())
				{
					byte releasedFlag = scanCode & 0x80;
					scanCode &= 0x7f;
					KeyCode key = scancodeToKeycodeMap[extendedScancode][scanCode];
					if (key == KeyCode::unknown && !releasedFlag)
					{
						isrcout << "Unknown keycode: 0x";
						if (extendedScancode)
							isrcout << "e0";
						isrcout << std::ostream::base::hex << scanCode << std::ostream::base::dec << '\n';
					}
					key = KeyCode((byte)key | releasedFlag);
					KeyEvent event = KeyEvent(key, currModKeys);
					insertEvent(regs, event);

					switch (event.getKeyCode())
					{
					case KeyCode::leftShift:
						releasedFlag ? currModKeys.clear(ModKeys::leftShift) : currModKeys.set(ModKeys::leftShift);
						break;
					case KeyCode::leftAlt:
						releasedFlag ? currModKeys.clear(ModKeys::leftAlt) : currModKeys.set(ModKeys::leftAlt);
						break;
					case KeyCode::leftControl:
						releasedFlag ? currModKeys.clear(ModKeys::leftCtrl) : currModKeys.set(ModKeys::leftCtrl);
						break;
					case KeyCode::rightShift:
						releasedFlag ? currModKeys.clear(ModKeys::rightShift) : currModKeys.set(ModKeys::rightShift);
						break;
					case KeyCode::rightAlt:
						releasedFlag ? currModKeys.clear(ModKeys::rightAlt) : currModKeys.set(ModKeys::rightAlt);
						break;
					case KeyCode::rightControl:
						releasedFlag ? currModKeys.clear(ModKeys::rightCtrl) : currModKeys.set(ModKeys::rightCtrl);
						break;
					case KeyCode::capsLock:
						if (!releasedFlag)
						{
							if (currModKeys.get(ModKeys::capsLock))
								currModKeys.clear(ModKeys::capsLock);
							else
								currModKeys.set(ModKeys::capsLock);
							sendCommand(Command::setLED, (currModKeys.get(ModKeys::capsLock) << 2) | (currModKeys.get(ModKeys::numLock) << 1));
						}
						break;
					case KeyCode::numlock:
						if (!releasedFlag)
						{
							if (currModKeys.get(ModKeys::numLock))
								currModKeys.clear(ModKeys::numLock);
							else
								currModKeys.set(ModKeys::numLock);
							sendCommand(Command::setLED, (currModKeys.get(ModKeys::capsLock) << 2) | (currModKeys.get(ModKeys::numLock) << 1));
						}
						break;
					}
				}
				if (extendedScancode)
					extendedScancode = false;
			}
		}
	}

	inline bool checkCharQueue() { return queueStart != queueEnd; }
	inline bool checkFullQueue() { return byte(queueEnd + 1) == queueStart; }

	void driver_getKeyEvent(registers_t &regs, bool expectingCharOnly)
	{
		KeyEvent *returnValue = (KeyEvent *)&regs.rax;
		bool blocking = regs.rdi;
		if (checkCharQueue())
		{
			// key event queue not empty, return immediately
			*returnValue = eventQueue[queueStart++];
			if (expectingCharOnly)
				regs.rax = returnValue->getChar();
			return;
		}

		// key event queue is empty
		if (blocking)
		{
			// block on the keyboard driver thread
			requests->push_back(KeyboardDriverRequest(Scheduler::getCurrentThread(), KeyboardDriverRequest::any, expectingCharOnly ? KeyboardDriverRequest::character : KeyboardDriverRequest::event));
			Scheduler::waitForThread(regs, keyboardDriverThread);
		}
		else
		{
			// return default value, do NOT block
			*returnValue = KeyEvent();
			if (expectingCharOnly)
				regs.rax = returnValue->getChar();
		}
	}
	void driver_getKeyPressedEvent(registers_t &regs, bool expectingCharOnly)
	{
		KeyEvent *returnValue = (KeyEvent *)&regs.rax;
		bool blocking = regs.rdi;
		while (checkCharQueue())
		{
			KeyEvent &event = eventQueue[queueStart++];
			if (event.isPressed()) // skip any event that is not a KeyPressedEvent
			{
				// key queue contains a KeyPressedEvent, return immediately
				*returnValue = event;
				if (expectingCharOnly)
					regs.rax = returnValue->getChar();
				return;
			}
		}

		// key event queue does not contain the desired event
		if (blocking)
		{
			// block on the keyboard driver thread
			requests->push_back(KeyboardDriverRequest(Scheduler::getCurrentThread(), KeyboardDriverRequest::pressed, expectingCharOnly ? KeyboardDriverRequest::character : KeyboardDriverRequest::event));
			Scheduler::waitForThread(regs, keyboardDriverThread);
		}
		else
		{
			// return default value, do NOT block
			*returnValue = KeyEvent();
			if (expectingCharOnly)
				regs.rax = returnValue->getChar();
		}
	}
	void driver_getKeyReleasedEvent(registers_t &regs, bool expectingCharOnly)
	{
		KeyEvent *returnValue = (KeyEvent *)&regs.rax;
		bool blocking = regs.rdi;
		while (checkCharQueue())
		{
			KeyEvent &event = eventQueue[queueStart++];
			if (event.isReleased()) // skip any event that is not a KeyReleasedEvent
			{
				// key queue contains a KeyReleasedEvent, return immediately
				*returnValue = event;
				if (expectingCharOnly)
					regs.rax = returnValue->getChar();
				return;
			}
		}

		// key event queue does not contain the desired event
		if (blocking)
		{
			// block on the keyboard driver thread
			requests->push_back(KeyboardDriverRequest(Scheduler::getCurrentThread(), KeyboardDriverRequest::released, expectingCharOnly ? KeyboardDriverRequest::character : KeyboardDriverRequest::event));
			Scheduler::waitForThread(regs, keyboardDriverThread);
		}
		else
		{
			// return default value, do NOT block
			*returnValue = KeyEvent();
			if (expectingCharOnly)
				regs.rax = returnValue->getChar();
		}
	}

	void Syscall(registers_t &regs)
	{
		switch (regs.rbx)
		{
		case SYSCALL_KEYBOARD_KEYEVENT:
		case SYSCALL_KEYBOARD_KEYEVENT_CHAR:
		{
			return driver_getKeyEvent(regs, regs.rbx == SYSCALL_KEYBOARD_KEYEVENT_CHAR);
		}
		case SYSCALL_KEYBOARD_KEYPRESSEDEVENT:
		case SYSCALL_KEYBOARD_KEYPRESSEDEVENT_CHAR:
		{
			return driver_getKeyPressedEvent(regs, regs.rbx == SYSCALL_KEYBOARD_KEYPRESSEDEVENT_CHAR);
		}
		case SYSCALL_KEYBOARD_KEYRELEASEDEVENT:
		case SYSCALL_KEYBOARD_KEYRELEASEDEVENT_CHAR:
		{
			return driver_getKeyReleasedEvent(regs, regs.rbx == SYSCALL_KEYBOARD_KEYRELEASEDEVENT_CHAR);
		}
		}
	}

	void sendCommand()
	{
		waitForWrite();
		sendDataNext = false;
		outb(dataPort, lastCommand >> 8);
	}
	void sendCommand(Command command, byte data)
	{
		lastCommand = (byte)command | (data << 8);
		expectingCommandResult = true;

		switch (command)
		{
		case Command::setLED:
			waitForWrite();
			sendDataNext = true;
			outb(dataPort, (byte)command);
			break;
		default:
			expectingCommandResult = false;
			break;
		}
	}
}