//	ObjectTalk Scripting Language
//	Copyright (c) 1993-2026 Johan A. Goossens. All rights reserved.
//
//	This work is licensed under the terms of the MIT license.
//	For a copy, see <https://opensource.org/licenses/MIT>.


//
//	Include files
//

#include "OtCircuitFactory.h"
#include "OtFaust.h"
#include "OtSpringReverb.h"


//
//	OtReverbCircuit
//

class OtReverbCircuit : public OtFaustEffectMono<OtSpringReverb> {
public:
	static constexpr const char* circuitName = "Spring Reverb";
	static constexpr OtCircuitClass::Category circuitCategory = OtCircuitClass::Category::effect;
};

static OtCircuitFactoryRegistration<OtReverbCircuit> registration;
