#include "Globals.h"
#include "Exercise4.h"
#include "ModuleD3D12.h"
#include "Exercise2.h"
#include <Application.h>
#include "ModuleResources.h"
#include "ModuleShaderDescriptors.h"
#include <ImGuiPass.h>
#include <ReadData.h>
#include "ModuleCamera.h"

bool Exercise4::init() {
	bool ok = createVertexBuffer();
	ok = ok && createRootSignature();
	ok = ok && createPSO();

	if (ok)
	{
		ModuleResources* resources = app->getResources();
		ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();

		textureDog = resources->createTextureFromFile(std::wstring(L"Game/Assets/Textures/dog.dds"));

		if ((ok = textureDog) == true)
		{
			dogDescriptor = app->getShaderDescriptors()->allocTable();
			dogDescriptor.createTextureSRV(textureDog.Get());
		}
	}

	if (ok) {
		ModuleD3D12* d3d12 = app->getD3D12();
		debugDrawPass = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getDrawCommandQueue());
	}

	createMatrix();
	return ok;
}

void Exercise4::render() {
	static const char* samplerOptions = "Wrap with Bilinear\0Clamp with Bilinear\0Wrap with Point\0Clamp with Point\0";

	ImGui::SetNextWindowSize(ImVec2(300, 200), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Texture Viewer Options"))
	{
		ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
		ImGui::Checkbox("Show grid", &showGrid);
		ImGui::Checkbox("Show axis", &showAxis);
		ImGui::Combo("Sampler", &samplerOption, samplerOptions);
	}
	ImGui::End();

	ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
	ModuleSamplers* samplers = app->getSamplers();

	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
	ID3D12CommandQueue* commandQueue = d3d12->getDrawCommandQueue();

	commandList->Reset(d3d12->getCommandAllocator(), pso.Get());

	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &barrier);

	unsigned width = d3d12->getWindowWidth();
	unsigned height = d3d12->getWindowHeight();
	createMatrix();

	mvp = (model * view * proj).Transpose();

	D3D12_VIEWPORT viewport;
	viewport.TopLeftX = viewport.TopLeftY = 0;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.Width = float(width);
	viewport.Height = float(height);

	D3D12_RECT scissor;
	scissor.left = 0;
	scissor.top = 0;
	scissor.right = width;
	scissor.bottom = height;

	float clearColor[] = { 0.2f, 0.2f, 0.2f, 1.0f };
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getRenderTargetDescriptor();
	D3D12_CPU_DESCRIPTOR_HANDLE dsv = d3d12->getDepthStencilDescriptor();

	commandList->OMSetRenderTargets(1, &rtv, false, &dsv);
	commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0, nullptr);

	commandList->SetGraphicsRootSignature(rootSignature.Get());
	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	ID3D12DescriptorHeap* descriptorHeaps[] = { descriptors->getHeap(), samplers->getHeap() };
	commandList->SetDescriptorHeaps(2, descriptorHeaps);

	commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);
	commandList->SetGraphicsRootDescriptorTable(1, dogDescriptor.getGPUHandle());
	commandList->SetGraphicsRootDescriptorTable(2, samplers->getGPUHandle(ModuleSamplers::SamplerType(int(ModuleSamplers::LINEAR_WRAP))));

	commandList->DrawInstanced(6, 1, 0, 0);

	if (showGrid) dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
	if (showAxis) dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);

	debugDrawPass->record(commandList, width, height, view, proj);

	commandList->OMSetRenderTargets(1, &rtv, false, nullptr);
	d3d12->getImGuiPass()->record(commandList);

	barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &barrier);

	if (SUCCEEDED(commandList->Close()))
	{
		ID3D12CommandList* commandLists[] = { commandList };
		d3d12->getDrawCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);
	}
}

bool Exercise4::createVertexBuffer() {
	struct Vertex
	{
		Vector3 position;
		Vector2 uv;
	};

	static Vertex vertices[6] =
	{
		{ Vector3(-1.0f, -1.0f, 0.0f),	Vector2(-0.2f, 1.2f) },
		{ Vector3(-1.0f, 1.0f, 0.0f),	Vector2(-0.2f, -0.2f) },
		{ Vector3(1.0f, 1.0f, 0.0f),	Vector2(1.2f, -0.2f) },
		{ Vector3(-1.0f, -1.0f, 0.0f),	Vector2(-0.2f, 1.2f) },
		{ Vector3(1.0f, 1.0f, 0.0f),	Vector2(1.2f, -0.2f) },
		{ Vector3(1.0f, -1.0f, 0.0f),	Vector2(1.2f, 1.2f) }
	};

	Vector3 center = Vector3::Zero;
	for (const Vertex& v : vertices)
	{
		center += v.position;
	}
	center /= float(std::size(vertices));

	float maxRadius = 0.0f;
	for (const Vertex& v : vertices)
	{
		float dist = (v.position - center).Length();
		maxRadius = (std::max)(maxRadius, dist);
	}

	app->getCamera()->setFocus(center, maxRadius);

	vertexBuffer = app->getResources()->createDefaultBuffer(vertices, sizeof(vertices), "Exercise4");

	if (vertexBuffer)
	{
		vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
		vertexBufferView.StrideInBytes = sizeof(Vertex);
		vertexBufferView.SizeInBytes = sizeof(vertices);

		return true;
	}

	return false;
}

bool Exercise4::createRootSignature() {
	CD3DX12_ROOT_PARAMETER rootParameters[3] = {};
	CD3DX12_DESCRIPTOR_RANGE srvRange, sampRange;

	srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);
	sampRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, ModuleSamplers::COUNT, 0);

	rootParameters[0].InitAsConstants((sizeof(Matrix) / sizeof(UINT32)), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[2].InitAsDescriptorTable(1, &sampRange, D3D12_SHADER_VISIBILITY_PIXEL);

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
	rootSignatureDesc.Init(3, rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	ModuleD3D12* d3d12 = app->getD3D12();
	ComPtr<ID3DBlob> blob;
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr))) {
		return false;
	}

	if (FAILED(d3d12->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature)))) {
		return false;
	}

	return true;
}

bool Exercise4::createPSO() {
	D3D12_INPUT_ELEMENT_DESC inputLayout[] = { 
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 }
	};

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

	auto dataVS = DX::ReadData(L"Exercise4VS.cso");
	auto dataPS = DX::ReadData(L"Exercise4PS.cso");
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };

	// Depth Stencil
	psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
	psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;

	return SUCCEEDED(app->getD3D12()->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
}

void Exercise4::createMatrix() {
	ModuleD3D12* d3d12 = app->getD3D12();
	float width = float(d3d12->getWindowWidth());
	float height = float(d3d12->getWindowHeight());

	model = Matrix::Identity;
	float aspect = width / height;
	view = app->getCamera()->getViewMatrix();
	proj = app->getCamera()->getPerspectiveProj(aspect);
}