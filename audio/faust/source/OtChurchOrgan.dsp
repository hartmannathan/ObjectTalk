//	ObjectTalk Scripting Language
//	Copyright (c) 1993-2026 Johan A. Goossens. All rights reserved.
//
//	This work is licensed under the terms of the MIT license.
//	For a copy, see <https://opensource.org/licenses/MIT>.

declare name "Church Organ";
declare category "Instrument";
declare license "MIT";

import("stdfaust.lib");

p0 = hslider("[01]Root[style:knob]", 1, 0, 1, 0.01);
psub = hslider("[02]Sub[style:knob]", 1, 0, 1, 0.01);
p3 = hslider("[03]Third[style:knob]", 1, 0, 1, 0.01);
p5 = hslider("[04]Fifth[style:knob]", 1, 0, 1, 0.01);
p8 = hslider("[05]Eighth[style:knob]", 1, 0, 1, 0.01);

organ(freq) = (
	os.osc(freq) * p0 +
	os.osc(freq * 2) * p8 +
	os.osc(freq * 0.5) * psub * 0.5 +
	os.osc(freq * 1.5) * p5 * 0.3 +
	os.osc(freq * 3) * p5 * 0.9 +
	os.osc(freq * 4) * p8 * 0.8 +
	os.osc(freq * 5) * p3 * 0.7 +
	os.osc(freq * 6) * p5 * 0.6 +
	os.osc(freq * 8) * p8 * 0.6 +
	os.osc(freq * 10) * p3 * 0.2 +
	os.osc(freq * 12) * p5 * 0.1 +
	os.osc(freq * 16) * p8 * 0.4
) / 5;

process(freq) = hgroup("Church Organ", organ(freq));
