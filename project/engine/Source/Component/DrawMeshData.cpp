#include "DrawMeshData.h"
#include "EntityComponentSystem.h"
#include "GPUDataIndexPool.h"
#include "Model.h"
#include "Primitive.h"
#include "Mesh.h"

void DrawMeshDataSystem::TransferDrawMeshData(GPUDataPools &gpuDataPools) {
	registry_->ForEach<MeshInfoForAABB, DrawMeshData, Index<MeshInfoForAABB>, Index<DrawMeshData>>([&](Entity entity, MeshInfoForAABB *meshInfoForAABB, DrawMeshData *drawMeshData, Index<MeshInfoForAABB> *meshInfoForAABBIndex, Index<DrawMeshData> *drawMeshDataIndex) {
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

		const MeshInfoForAABB oldMeshInfoForAABB = gpuDataPools.meshInfoForAABBPool->GetData(*meshInfoForAABBIndex);
		Range oldVertexRange{ .offset = oldMeshInfoForAABB.vertexOffset, .count = oldMeshInfoForAABB.vertexCount };
		if (oldMeshInfoForAABB.vertexCount != meshInfoForAABB->vertexCount) {
			const Range newVertexRange = gpuDataPools.vertexDataForAABBPool->Allocator(vertices);
			if (!newVertexRange.IsValid()) {
				return;
			}
			gpuDataPools.vertexDataForAABBPool->Free(oldVertexRange);
			oldVertexRange = newVertexRange;
		} else {
			gpuDataPools.vertexDataForAABBPool->Update(oldVertexRange, vertices);
		}

		gpuDataPools.meshInfoForAABBPool->Update(*meshInfoForAABBIndex, *meshInfoForAABB);
		gpuDataPools.drawMeshDataPool->Update(*drawMeshDataIndex, *drawMeshData);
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

MeshInfoForAABB DrawMeshDataSystem::MakeMeshInfoForAABB(Range vertexRange, uint32_t aabbIndex) {
	return MeshInfoForAABB{
		.vertexOffset = vertexRange.offset,
		.vertexCount = vertexRange.count,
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