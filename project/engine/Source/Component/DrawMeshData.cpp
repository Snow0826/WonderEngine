#include "DrawMeshData.h"
#include "EntityComponentSystem.h"
#include "GPUDataIndexPool.h"
#include "Model.h"
#include "Primitive.h"
#include "Mesh.h"

void DrawMeshDataSystem::TransferDrawMeshData(GPUDataPools &gpuDataPools) {
	registry_->ForEach<Index<MeshInfoForAABB>, Index<DrawMeshData>, DirtyDrawMeshData>([&](Entity entity, Index<MeshInfoForAABB> *meshInfoAABBIndex, Index<DrawMeshData> *drawMeshDataIndex, DirtyDrawMeshData *dirtyDrawMeshData) {
		std::string meshName;
		ModelAsset *modelAsset = nullptr;
		if (auto model = registry_->GetComponent<Model>(entity)) {
			modelAsset = modelManager_->FindModel(model->name);
			if (modelAsset && !modelAsset->modelData.meshes.empty()) {
				const MeshData mesh = modelAsset->modelData.meshes.back();
				meshName = mesh.meshName;
			}
		} else if (auto primitive = registry_->GetComponent<Primitive>(entity)) {
			meshName = primitive->meshName;
		}

		const auto vertices = MakeVertexDataForAABB(meshName);
		if (vertices.empty()) {
			return;
		}
		const uint32_t vertexCount = static_cast<uint32_t>(vertices.size());
		const MeshInfoForAABB meshInfoForAABB = gpuDataPools.meshInfoForAABBPool->GetData(*meshInfoAABBIndex);
		Range vertexRange{ .offset = meshInfoForAABB.vertexOffset, .count = meshInfoForAABB.vertexCount };
		if (meshInfoForAABB.vertexCount != vertexCount) {
			const Range newRange = gpuDataPools.vertexDataForAABBPool->Allocator(vertices);
			if (!newRange.IsValid()) {
				return;
			}
			gpuDataPools.vertexDataForAABBPool->Free(vertexRange);
			vertexRange = newRange;
		} else {
			gpuDataPools.vertexDataForAABBPool->Update(vertexRange, vertices);
		}
		gpuDataPools.meshInfoForAABBPool->Update(*meshInfoAABBIndex, MakeMeshInfoForAABB(meshName, vertexRange.offset, drawMeshDataIndex->value));
		gpuDataPools.drawMeshDataPool->Update(*drawMeshDataIndex, MakeDrawMeshData(meshName));
		}, exclude<Disabled>());
}

std::vector<VertexDataForAABB> DrawMeshDataSystem::MakeVertexDataForAABB(const std::string &meshName) {
	const uint32_t count = meshManager_->GetVertexCount(meshName);
	const VertexData *source = meshManager_->GetVertexData(meshName);
	if (!source || count == 0) {
		return {};
	}

	std::vector<VertexDataForAABB> vertices(count);
	for (uint32_t i = 0; i < count; ++i) {
		vertices[i].position = source[i].position;
	}
	return vertices;
}

MeshInfoForAABB DrawMeshDataSystem::MakeMeshInfoForAABB(const std::string &meshName, uint32_t vertexOffset, uint32_t aabbIndex) {
	return MeshInfoForAABB{
		.vertexOffset = vertexOffset,
		.vertexCount = meshManager_->GetVertexCount(meshName),
		.aabbIndex = aabbIndex
	};
}

DrawMeshData DrawMeshDataSystem::MakeDrawMeshData(const std::string &meshName) {
	return DrawMeshData{
		.vertexBufferView = meshManager_->GetVertexBufferView(meshName),
		.indexBufferView = meshManager_->GetIndexBufferView(meshName),
		.indexCount = meshManager_->GetIndexCount(meshName)
	};
}
