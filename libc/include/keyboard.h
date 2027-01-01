#pragma once
#include "keycode.h"

namespace Keyboard
{
	struct ModKeys
	{
		enum MaskBits : byte
		{
			leftShift = 0x1,
			leftAlt = 0x2,
			leftCtrl = 0x4,
			rightShift = 0x8,
			rightAlt = 0x10,
			rightCtrl = 0x20,
			capsLock = 0x40,
			numLock = 0x80
		} mask;

		inline ModKeys() : mask(MaskBits(0)) {}

		inline bool get(uint bits) { return mask & bits; }

		inline void set(uint bits) { mask = MaskBits(mask | bits); }
		inline void clear(uint bits) { mask = MaskBits(mask & ~bits); }
	};

	struct KeyEvent
	{
		KeyCode keyCode;
		ModKeys modKeys;

		inline KeyEvent() : keyCode(KeyCode::unknown), modKeys() {}
		inline KeyEvent(KeyCode keyCode, ModKeys modKeys) : keyCode(keyCode), modKeys(modKeys) {}

		inline KeyCode getKeyCode() { return KeyCode((byte)keyCode & ~(byte)KeyCode::keyReleasedFlag); }
		inline bool isReleased() { return (byte)keyCode & (byte)KeyCode::keyReleasedFlag; }
		inline bool isPressed() { return !isReleased(); }

		char getChar()
		{
			switch (getKeyCode())
			{
			case KeyCode::A:
			case KeyCode::B:
			case KeyCode::C:
			case KeyCode::D:
			case KeyCode::E:
			case KeyCode::F:
			case KeyCode::G:
			case KeyCode::H:
			case KeyCode::I:
			case KeyCode::J:
			case KeyCode::K:
			case KeyCode::L:
			case KeyCode::M:
			case KeyCode::N:
			case KeyCode::O:
			case KeyCode::P:
			case KeyCode::Q:
			case KeyCode::R:
			case KeyCode::S:
			case KeyCode::T:
			case KeyCode::U:
			case KeyCode::V:
			case KeyCode::W:
			case KeyCode::X:
			case KeyCode::Y:
			case KeyCode::Z:
				return (char)keyCode - (char)KeyCode::A + (modKeys.get(ModKeys::leftShift | ModKeys::rightShift) ^ modKeys.get(ModKeys::capsLock) ? 'A' : 'a');
			case KeyCode::numpad_0:
			case KeyCode::numpad_1:
			case KeyCode::numpad_2:
			case KeyCode::numpad_3:
			case KeyCode::numpad_4:
			case KeyCode::numpad_5:
			case KeyCode::numpad_6:
			case KeyCode::numpad_7:
			case KeyCode::numpad_8:
			case KeyCode::numpad_9:
				if (modKeys.get(ModKeys::numLock))
					return '0' + ((char)keyCode - (char)KeyCode ::numpad_0);
				return 0;
			case KeyCode::alpha0:
			case KeyCode::alpha1:
			case KeyCode::alpha2:
			case KeyCode::alpha3:
			case KeyCode::alpha4:
			case KeyCode::alpha5:
			case KeyCode::alpha6:
			case KeyCode::alpha7:
			case KeyCode::alpha8:
			case KeyCode::alpha9:
			{
				char d = (char)keyCode - (char)KeyCode::alpha0;
				if (modKeys.get(ModKeys::leftShift | ModKeys::rightShift))
					return ")!@#$%^&*("[d];
				return '0' + d;
			}
			case KeyCode::numpad_minus:
			case KeyCode::numpad_plus:
			case KeyCode::numpad_star:
			case KeyCode::numpad_slash:
			case KeyCode::numpad_enter:
			case KeyCode::numpad_dot:
			{
				char d = (char)keyCode - (char)KeyCode::numpad_minus;
				return "-+*/\r."[d];
			}
			case KeyCode::alpha_minus:
			case KeyCode::alpha_equal:
			case KeyCode::backspace:
			case KeyCode::bracketOpen:
			case KeyCode::bracketClosed:
			case KeyCode::backslash:
			case KeyCode::semicolon:
			case KeyCode::singleQuote:
			case KeyCode::enter:
			case KeyCode::comma:
			case KeyCode::alpha_dot:
			case KeyCode::slash:
			{
				char d = (char)keyCode - (char)KeyCode::alpha_minus;
				if (modKeys.get(ModKeys::leftShift | ModKeys::rightShift))
					return "_+\b{}|:\"\r<>?"[d];
				return "-=\b[]\\;'\r,./"[d];
			}
			case KeyCode::space:
				return ' ';
			}
			return 0;
		}
	};
}

#include <syscall.h>