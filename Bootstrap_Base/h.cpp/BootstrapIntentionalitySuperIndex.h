#pragma once

namespace Q_A {
	// Bootstrap_Base plugin private intentionality super-index space.
	// Base 0x20000 is independent of the kernel IntentionalitySuperIndex (0x10000)
	// and the legacy Intentionality_SuperIndex_Old (0xffff). The legacy base plus
	// slot codes (<=39) would overflow into the kernel range, hence the move.
	namespace BootstrapIntentionalitySuperIndex {
		constexpr unsigned int ISIOffset	= 0x20000;

		// Common slots
		constexpr unsigned int EmptyIntentionality		= 0;
		constexpr unsigned int CannedData				= 2;
		constexpr unsigned int ShowStream				= 4;

		// SBI solution object slots (same slot semantics as Intentionality_SuperIndex_Old)
		constexpr unsigned int SBIIAOI					= 1;
		constexpr unsigned int SBCNMI					= 3;
		constexpr unsigned int SBCNSI					= 4;
		constexpr unsigned int SBCNII					= 5;
		constexpr unsigned int SBCNILI					= 6;
		constexpr unsigned int SBILI					= 7;
		constexpr unsigned int SBIAOI					= 8;
		constexpr unsigned int SBCNISI					= 9;
		constexpr unsigned int SBCNISEESI				= 10;
		constexpr unsigned int SBCNIII					= 11;
		constexpr unsigned int SBILSI					= 12;
		constexpr unsigned int SBILSEESI				= 13;
		constexpr unsigned int SBILII					= 14;
		constexpr unsigned int GPIS						= 15;
		constexpr unsigned int GPISEES					= 16;
		constexpr unsigned int GPII						= 17;
		constexpr unsigned int SBICNMI					= 18;
		constexpr unsigned int SBICNSI					= 19;
		constexpr unsigned int SBICNII					= 20;
		constexpr unsigned int SBICNILI					= 21;
		constexpr unsigned int SBICNISI					= 22;
		constexpr unsigned int SBICNISEESI				= 23;
		constexpr unsigned int SBICNIII					= 24;
		constexpr unsigned int HDC						= 25;
		constexpr unsigned int SBIILI					= 26;
		constexpr unsigned int SBIILSI					= 27;
		constexpr unsigned int SBIILSEESI				= 28;
		constexpr unsigned int SBIILII					= 29;
		constexpr unsigned int SBRI						= 30;
		constexpr unsigned int SBRISI					= 31;
		constexpr unsigned int SBRISEESI				= 32;
		constexpr unsigned int SBRIII					= 33;
		constexpr unsigned int SBRLI					= 34;
		constexpr unsigned int SBRLISI					= 35;
		constexpr unsigned int SBRLISEESI				= 36;
		constexpr unsigned int SBRLIII					= 37;
		constexpr unsigned int GAIO						= 38;
		constexpr unsigned int ISIAI					= 39;

		// Plugin-private knowledge-base object dictionary super-index (the dictionary object itself)
		constexpr unsigned int BootstrapSIID			= 40;

		// Plugin registration super-index inside CoreKRSManager
		constexpr unsigned int BootstrapKRSM			= 41;
	}
}