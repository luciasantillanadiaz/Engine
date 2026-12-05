#include "Globals.h"
#include "ModuleResources.h"
#include <ModuleD3D12.h>
#include <Application.h>
#include <DirectXTex.h>

ModuleResources::ModuleResources() {}
ModuleResources::~ModuleResources() {}

bool ModuleResources::init() {
    ModuleD3D12* d3d12 = app->getD3D12();
    ID3D12Device4* device = d3d12->getDevice();

    bool ok = SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator)));
    ok = ok && SUCCEEDED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList)));
    ok = ok && SUCCEEDED(commandList->Reset(commandAllocator.Get(), nullptr));

    return ok;
}

bool ModuleResources::cleanUp() { return true; }

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(size_t size, const char* name)
{
    ID3D12Device2* device = app->getD3D12()->getDevice();

    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer));

    if (name)
    {
        std::wstring convertStr(name, name + strlen(name));
        buffer->SetName(convertStr.c_str());
    }

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size, const char* name) {
    ComPtr<ID3D12Resource> buffer = createUploadBuffer(size, name);

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);
    buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));

    memcpy(pData, data, size);

    buffer->Unmap(0, nullptr);

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(size_t size, D3D12_RESOURCE_FLAGS flags, const char* name)
{
    ID3D12Device2* device = app->getD3D12()->getDevice();

    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size, flags);
    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer));

    if (name)
    {
        std::wstring convertStr(name, name + strlen(name));
        buffer->SetName(convertStr.c_str());
    }

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size, const char* name) {
    ComPtr<ID3D12Resource> vertexBuffer = createDefaultBuffer(size, D3D12_RESOURCE_FLAG_NONE, name);
    ComPtr<ID3D12Resource> stagingBuffer = createUploadBuffer(size, nullptr);

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);
    stagingBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
    memcpy(pData, data, size);
    stagingBuffer->Unmap(0, nullptr);

    ModuleD3D12* d3d12 = app->getD3D12();
    commandList->CopyResource(vertexBuffer.Get(), stagingBuffer.Get());
    commandList->Close();
    ID3D12CommandList* commandLists[] = { commandList.Get() };
    d3d12->getDrawCommandQueue()->ExecuteCommandLists(1, commandLists);

    d3d12->flush();

    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);

    return vertexBuffer;
}

ComPtr<ID3D12Resource> ModuleResources::createTextureFromFile(const std::filesystem::path& path, bool defaultSRGB)
{
    const wchar_t* fileName = path.c_str();
    ScratchImage image;
    bool ok = SUCCEEDED(LoadFromDDSFile(fileName, DDS_FLAGS_NONE, nullptr, image));
    ok = ok || SUCCEEDED(LoadFromHDRFile(fileName, nullptr, image));
    ok = ok || SUCCEEDED(LoadFromTGAFile(fileName, defaultSRGB ? TGA_FLAGS_DEFAULT_SRGB : TGA_FLAGS_NONE, nullptr, image));
    ok = ok || SUCCEEDED(LoadFromWICFile(fileName, defaultSRGB ? DirectX::WIC_FLAGS_DEFAULT_SRGB : DirectX::WIC_FLAGS_NONE, nullptr, image));

    if (ok)
    {
        ScratchImage decompressedImage;
        ScratchImage mipmappedImage;
        const ScratchImage* imageToUpload = &image;
        const TexMetadata& metadata = image.GetMetadata();

        if (metadata.dimension == TEX_DIMENSION_TEXTURE2D && metadata.mipLevels == 1
            && (metadata.width > 1 || metadata.height > 1))
        {
            if (IsCompressed(metadata.format))
            {
                DXGI_FORMAT decompressedFormat = IsSRGB(metadata.format)
                    ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB
                    : DXGI_FORMAT_R8G8B8A8_UNORM;
                if (metadata.format == DXGI_FORMAT_BC6H_UF16 || metadata.format == DXGI_FORMAT_BC6H_SF16)
                    decompressedFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;

                HRESULT hr = Decompress(image.GetImages(), image.GetImageCount(), metadata, decompressedFormat, decompressedImage);
                if (FAILED(hr))
                {
                    OutputDebugStringW((L"Failed to decompress texture for mipmap generation: " + path.wstring() + L"\n").c_str());
                    return nullptr;
                }
                imageToUpload = &decompressedImage;
            }

            const TexMetadata& sourceMetadata = imageToUpload->GetMetadata();
            HRESULT hr = GenerateMipMaps(
                imageToUpload->GetImages(),
                imageToUpload->GetImageCount(),
                sourceMetadata,
                TEX_FILTER_DEFAULT,
                0,
                mipmappedImage);
            if (FAILED(hr))
            {
                OutputDebugStringW((L"Failed to generate texture mipmaps: " + path.wstring() + L"\n").c_str());
                return nullptr;
            }
            imageToUpload = &mipmappedImage;
        }

        return createTextureFromImage(*imageToUpload, path.string().c_str());
    }

    return nullptr;
}

ComPtr<ID3D12Resource> ModuleResources::createTextureFromImage(const ScratchImage& image, const char* name)
{
    ModuleD3D12* d3d12 = app->getD3D12();
    ID3D12Device2* device = d3d12->getDevice();

    ComPtr<ID3D12Resource> texture;
    const TexMetadata& metaData = image.GetMetadata();

    _ASSERTE(metaData.dimension == TEX_DIMENSION_TEXTURE2D);

    if (metaData.dimension == TEX_DIMENSION_TEXTURE2D)
    {
        ID3D12Resource* texturePtr = nullptr;
        bool ok = SUCCEEDED(CreateTexture(device, metaData, &texturePtr));

        ComPtr<ID3D12Resource> upload;
        if (ok)
        {
            texture = texturePtr;
            texturePtr->Release();

            upload = createUploadBuffer(GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount())));
            ok = upload != nullptr;
        }

        if (ok)
        {
            std::vector<D3D12_SUBRESOURCE_DATA> subData;
            subData.reserve(image.GetImageCount());

            ok = SUCCEEDED(PrepareUpload(device, image.GetImages(), image.GetImageCount(), metaData, subData));

            ok = ok && UpdateSubresources(commandList.Get(), texture.Get(), upload.Get(), 0, 0, UINT(image.GetImageCount()), subData.data()) != 0;
        }

        if (ok)
        {
            CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(texture.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
            commandList->ResourceBarrier(1, &barrier);
            commandList->Close();

            ID3D12CommandList* commandLists[] = { commandList.Get() };
            ID3D12CommandQueue* queue = d3d12->getDrawCommandQueue();

            queue->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);

            d3d12->flush();

            commandAllocator->Reset();
            ok = SUCCEEDED(commandList->Reset(commandAllocator.Get(), nullptr));

            texture->SetName(std::wstring(name, name + strlen(name)).c_str());
            return texture;
        }
    }

    return ComPtr<ID3D12Resource>();
}