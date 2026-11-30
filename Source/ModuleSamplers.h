#pragma once

#include "Module.h"

class ModuleSamplers : public Module {
public:
	enum SamplerType {
		POINT,
		LINEAR,
		ANISOTROPIC,
		COUNT
	};

	ModuleSamplers();
	~ModuleSamplers();

	bool init() override;
	bool cleanUp() override;

private:
	UINT count = 0;
};