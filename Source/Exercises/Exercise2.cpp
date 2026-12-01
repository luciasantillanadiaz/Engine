#include "Globals.h"
#include "Application.h"
#include "ModuleD3D12.h"
#include "Exercise2.h"
#include "ModuleResources.h"
#include <ReadData.h>

bool Exercise2::init() {
	bool ok = createVertexBuffer();
	ok = ok && createRootSignature();
	ok = ok && createPSO();

	return ok;
}

void Exercise2::render() {
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
	ID3D12CommandAllocator* commandAllocator = d3d12->getCommandAllocator();

	commandList->Reset(commandAllocator, pso.Get());

	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &barrier);

	float clearColor[] = { 0.2f, 0.2f, 0.2f, 1.0f };
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getRenderTargetDescriptor();

	commandList->OMSetRenderTargets(1, &rtv, false, nullptr);
	commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);

	commandList->SetGraphicsRootSignature(rootSignature.Get());
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	/* Configura el Rasterizer Stage */
	LONG width = (LONG)d3d12->getWindowWidth();
	LONG height = (LONG)d3d12->getWindowHeight();
	/* The viewport defines the transformation that maps that normalized [-1, 1] space onto actual pixel 
	coordinates on your render target (and depth values in your depth buffer):*/
	D3D12_VIEWPORT viewport{ 0.0, 0.0, float(width), float(height), 0.0, 1.0 };
	/* Any pixel that falls outside this rectangle is immediately discarded before reaching the Pixel Shader */
	D3D12_RECT scissor{ 0, 0, width, height };
	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);

	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->DrawInstanced(3, 1, 0, 0);

	barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &barrier);

	commandList->Close();
	ID3D12CommandList* commandLists[] = { commandList };
	d3d12->getDrawCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);
}

bool Exercise2::createVertexBuffer() {
	struct Vertex {
		float x, y, z;
	};

	Vertex vertices[3] =
	{
		{ -1.0f,	-1.0f,	0.0f },	// 0
		{ 0.0f,		1.0f,	0.0f },	// 1
		{ 1.0f,		-1.0f,	0.0f }	// 2
	};

	vertexBuffer = app->getResources()->createDefaultBuffer(vertices, sizeof(vertices), "Exercise2");

	vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vertexBufferView.StrideInBytes = sizeof(Vertex);
	vertexBufferView.SizeInBytes = sizeof(vertices);

	return true;
}

bool Exercise2::createPSO() {
	/* Input Layout : Define cómo debe leer la GPU los datos pasados del vertex buffer */
	/* En este caso los datos se agrupan en vectores de 3 floats, que es lo que representa -> R32G32B32_FLOAT */
	/* MY_POSITION es un parámetro que debe coincidir con la etiqueta del shader */
	D3D12_INPUT_ELEMENT_DESC inputLayout[] = { { "MY_POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 } };
	
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	psoDesc.InputLayout = { inputLayout, sizeof(inputLayout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };
	psoDesc.pRootSignature = rootSignature.Get();

	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.NumRenderTargets = 1;
	psoDesc.SampleDesc = { 1, 0 };
	psoDesc.SampleMask = 0xffffffff;
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

	auto dataVS = DX::ReadData(L"Exercise2VS.cso");
	auto dataPS = DX::ReadData(L"Exercise2PS.cso");
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };

	return SUCCEEDED(app->getD3D12()->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
}

/* Root Signature is an object that contains a description of the layout of the
resources (buffers, textures, etc…) used by the different shaders. */
bool Exercise2::createRootSignature() {
	ModuleD3D12* d3d12 = app->getD3D12();

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
	rootSignatureDesc.Init(0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	ComPtr<ID3DBlob> blob;
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr))) {
		return false;
	}

	if (FAILED(d3d12->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature)))) {
		return false;
	}

	return true;
}