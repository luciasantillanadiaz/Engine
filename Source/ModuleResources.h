#pragma once

#include "Module.h"

class ModuleResources : public Module {
public:
	ModuleResources();
	~ModuleResources();

	bool init() override;
	bool cleanUp() override;

	ComPtr<ID3D12Resource> createUploadBuffer(size_t size, const char* name);
	ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size, const char* name = nullptr);

	ComPtr<ID3D12Resource> createDefaultBuffer(size_t size, D3D12_RESOURCE_FLAGS flags, const char* name);
	ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size, const char* name = nullptr);

private:
	ComPtr<ID3D12CommandAllocator> commandAllocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;
};