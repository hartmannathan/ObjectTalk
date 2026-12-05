//	ObjectTalk Scripting Language
//	Copyright (c) 1993-2026 Johan A. Goossens. All rights reserved.
//
//	This work is licensed under the terms of the MIT license.
//	For a copy, see <https://opensource.org/licenses/MIT>.

declare name "Freeverb";
declare category "Reverb";
declare license "MIT";

import("stdfaust.lib");

process = hgroup("Freeverb",
	_,_ <: (*(wet) * fixedGain, *(wet) * fixedGain : re.stereo_freeverb(size, allpassfeed, damping, spatSpread)), *(dry), *(dry) :> _,_ with {
		roomScale = 0.28;
		offsetroom = 0.7;
		allpassfeed = 0.5;
		dampingScale = 0.4;
		fixedGain = 0.1;
		origSR = 44100;

		size = vslider("[0]Size[style:knob]", 0.6, 0, 1, 0.01) *roomScale * origSR / ma.SR + offsetroom;
		damping = vslider("[1]Damping[style:knob]", 0.5, 0, 1, 0.01) * dampingScale * origSR / ma.SR;
		amount = vslider("[2]Amount[style:knob]", 0.3, 0, 1, 0.01) : si.smoo;
		spatSpread = vslider("[3]Spread[style: knob]", 0.5, 0, 1, 0.01) * 46 * ma.SR / origSR : int;
		dry = 1 - amount * 0.5;
		wet = amount;
	}
);
