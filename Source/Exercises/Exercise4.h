#pragma once

#include "Module.h"
#include "DebugDrawPass.h"
#include "ModuleSamplers.h"
#include "ShaderTableDesc.h"

class Exercise4 : public Module {
public:
	bool init() override;
	void render() override;

private:
	ComPtr<ID3D12Resource>			vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW		vertexBufferView;
	ComPtr<ID3D12RootSignature>		rootSignature;
	ComPtr<ID3D12PipelineState>		pso;

	ComPtr<ID3D12Resource>          textureDog;
	ShaderTableDesc                 dogDescriptor;

	bool                            showAxis = true;
	bool                            showGrid = true;
	int                             samplerOption = 0;

	std::unique_ptr<DebugDrawPass>  debugDrawPass;

	Matrix mvp;
	Matrix model;
	Matrix view;
	Matrix proj;

	bool createVertexBuffer();
	bool createPSO();
	bool createRootSignature();
	void createMatrix();
};