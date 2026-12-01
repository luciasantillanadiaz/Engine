#pragma once

#include "Module.h"
#include <filesystem>

namespace DirectX { class ScratchImage;  struct TexMetadata; }

class ModuleResources : public Module {
public:
	ModuleResources();
	~ModuleResources();

	bool init() override;
	bool cleanUp() override;

	ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size, const char* name = nullptr);
	ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size, const char* name = nullptr);
	ComPtr<ID3D12Resource> createTextureFromFile(const std::filesystem::path& path, bool defaultSRGB = false);

private:
	ComPtr<ID3D12CommandAllocator> commandAllocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;

	ComPtr<ID3D12Resource> createUploadBuffer(size_t size, const char* name = nullptr);
	ComPtr<ID3D12Resource> createDefaultBuffer(size_t size, D3D12_RESOURCE_FLAGS flags, const char* name = nullptr);
	ComPtr<ID3D12Resource> createTextureFromImage(const ScratchImage& image, const char* name);
};