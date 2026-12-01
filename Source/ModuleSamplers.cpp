#include "Globals.h"
#include "ModuleSamplers.h"
#include <ModuleD3D12.h>
#include <Application.h>

ModuleSamplers::ModuleSamplers() { }
ModuleSamplers::~ModuleSamplers() { }

bool ModuleSamplers::init()
{
	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.NumDescriptors = COUNT;
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	ModuleD3D12* d3d12 = app->getD3D12();
	d3d12->getDevice()->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap));
	samplerDescriptorSize = d3d12->getDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

    cpuStart = samplerHeap->GetCPUDescriptorHandleForHeapStart();
    gpuStart = samplerHeap->GetGPUDescriptorHandleForHeapStart();

    D3D12_SAMPLER_DESC samplers[COUNT] = {
        {
            D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            0.0f, 16, D3D12_COMPARISON_FUNC_NONE,
            { 0.0f, 0.0f, 0.0f, 0.0f },
            0.0f, D3D12_FLOAT32_MAX
        },

        {
            D3D12_FILTER_MIN_MAG_MIP_POINT,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            0, 16, D3D12_COMPARISON_FUNC_NONE,
            { 0.0f, 0.0f, 0.0f, 0.0f },
            0.0f, D3D12_FLOAT32_MAX
        },

        {
            D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            0, 16, D3D12_COMPARISON_FUNC_NONE,
            { 0.0f, 0.0f, 0.0f, 0.0f },
            0.0f, D3D12_FLOAT32_MAX
        },

        {
            D3D12_FILTER_MIN_MAG_MIP_POINT,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            0, 16, D3D12_COMPARISON_FUNC_NONE,
            { 0.0f, 0.0f, 0.0f, 0.0f },
            0.0f, D3D12_FLOAT32_MAX
        }
    };

    for (uint32_t i = 0; i < COUNT; ++i)
    {
        d3d12->getDevice()->CreateSampler(&samplers[i], CD3DX12_CPU_DESCRIPTOR_HANDLE(cpuStart, i, samplerDescriptorSize));
    }

	return true;
}

bool ModuleSamplers::cleanUp()
{
    return true;
}