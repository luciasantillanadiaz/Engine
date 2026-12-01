#pragma once

#include "Module.h"

class ModuleSamplers : public Module {
public:
	enum SamplerType {
		LINEAR_WRAP,
		POINT_WRAP,
		LINEAR_CLAMP,
		POINT_CLAMP,
		COUNT
	};

	ModuleSamplers();
	~ModuleSamplers();

	bool init() override;
	bool cleanUp() override;

	D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(SamplerType type) const
	{
		_ASSERTE(type < COUNT);

		return CD3DX12_CPU_DESCRIPTOR_HANDLE(cpuStart, type, samplerDescriptorSize);
	}

	D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(SamplerType type) const
	{
		_ASSERTE(type < COUNT);

		return CD3DX12_GPU_DESCRIPTOR_HANDLE(gpuStart, type, samplerDescriptorSize);
	}

	ID3D12DescriptorHeap* getHeap() { return samplerHeap.Get(); }

private:
	ComPtr<ID3D12DescriptorHeap> samplerHeap;
	D3D12_CPU_DESCRIPTOR_HANDLE cpuStart = { 0 };
	D3D12_GPU_DESCRIPTOR_HANDLE gpuStart = { 0 };
	UINT samplerDescriptorSize = 0;
};