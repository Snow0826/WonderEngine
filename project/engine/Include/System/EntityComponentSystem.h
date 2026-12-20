#pragma once
#include <vector>
#include <memory>
#include <Entity.h>

/// @brief 除外コンポーネント
/// @tparam ...Ts 除外するコンポーネントの型
template<typename... Ts>
struct exclude final {};

/// @brief 無効化コンポーネント
struct Disabled final {};

/// @brief コンポーネントプールのインターフェース
class IComponentPool {
public:
	/// @brief デストラクタ
	virtual ~IComponentPool() = default;

	/// @brief コンポーネントの追加
	/// @param entityIndex エンティティのインデックス
	virtual void AddComponent(uint32_t entityIndex) = 0;

	/// @brief コンポーネントの削除
	/// @param entityIndex エンティティのインデックス
	virtual void RemoveComponent(uint32_t entityIndex) = 0;

	/// @brief コンポーネントの有無を確認
	/// @param entityIndex エンティティのインデックス
	/// @return コンポーネントが存在する場合はtrueを返す
	virtual bool HasComponent(uint32_t entityIndex) const = 0;

	/// @brief エンティティのインデックスの配列を取得
	/// @return エンティティのインデックスの配列への参照
	virtual const std::vector<uint32_t> &GetEntityIndices() const = 0;

	/// @brief コンポーネント数の取得
	/// @return コンポーネント数
	virtual size_t GetSize() const = 0;

	/// @brief コンポーネントをクリア
	virtual void ClearComponent() = 0;
};

/// @brief コンポーネントプール
/// @tparam T コンポーネントの型
template<typename T>
class ComponentPool final : public IComponentPool {
public:
	ComponentPool() {
		dense_.reserve(kMaxEntity);
		entityIndices_.reserve(kMaxEntity);
		sparse_.reserve(kMaxEntity);
	}

	/// @brief コンポーネントの追加
	/// @param entityIndex エンティティのインデックス
	/// @param component コンポーネント
	void AddComponent(uint32_t entityIndex, const T &component) {
		if (entityIndex >= sparse_.size()) {
			sparse_.resize(entityIndex + 1, kInvalid);
		}

		if (HasComponent(entityIndex)) {
			dense_[sparse_[entityIndex]] = component;
			return;
		}

		uint32_t denseIndex = static_cast<uint32_t>(dense_.size());
		dense_.emplace_back(component);
		entityIndices_.emplace_back(entityIndex);
		sparse_[entityIndex] = denseIndex;
	}

	/// @brief コンポーネントの追加（デフォルトコンストラクタ版）
	/// @param entityIndex エンティティのインデックス
	void AddComponent(uint32_t entityIndex) override {
		AddComponent(entityIndex, T{});
	}

	/// @brief コンポーネントの削除
	/// @param entityIndex エンティティのインデックス
	void RemoveComponent(uint32_t entityIndex) override {
		if (!HasComponent(entityIndex)) {
			return;
		}

		uint32_t denseIndex = sparse_[entityIndex];
		uint32_t last = static_cast<uint32_t>(dense_.size() - 1);
		dense_[denseIndex] = dense_[last];
		entityIndices_[denseIndex] = entityIndices_[last];
		sparse_[entityIndices_[denseIndex]] = denseIndex;
		dense_.pop_back();
		entityIndices_.pop_back();
		sparse_[entityIndex] = kInvalid;
	}

	/// @brief コンポーネントの有無を確認
	/// @param entityIndex エンティティのインデックス
	/// @return コンポーネントが存在する場合はtrueを返す
	bool HasComponent(uint32_t entityIndex) const override {
		return entityIndex < sparse_.size() && sparse_[entityIndex] != kInvalid;
	}

	/// @brief コンポーネントの取得
	/// @param entityIndex エンティティのインデックス
	/// @return コンポーネントへのポインタ、存在しない場合はnullptrを返す
	T *GetComponent(uint32_t entityIndex) {
		return HasComponent(entityIndex) ? &dense_[sparse_[entityIndex]] : nullptr;
	}

	/// @brief エンティティのインデックスの配列を取得
	/// @return エンティティのインデックスの配列への参照
	const std::vector<uint32_t> &GetEntityIndices() const override { return entityIndices_; }

	/// @brief コンポーネント数の取得
	/// @return コンポーネント数
	size_t GetSize() const override { return dense_.size(); }

	/// @brief コンポーネントをクリア
	void ClearComponent() override {
		dense_.clear();
		entityIndices_.clear();
		std::fill(sparse_.begin(), sparse_.end(), kInvalid);
	}

private:
	static inline constexpr uint32_t kInvalid = std::numeric_limits<uint32_t>::max();	// 無効なインデックス値
	static inline constexpr uint32_t kMaxEntity = 1000000;	// 最大エンティティ数
	std::vector<T> dense_;					// 実データの配列
	std::vector<uint32_t> entityIndices_;	// エンティティのインデックスの配列
	std::vector<uint32_t> sparse_;			// スパース配列
};

/// @brief レジストリ
class Registry final {
public:
	/// @brief エンティティの生成
	/// @return 生成されたエンティティID
	Entity GenerateEntity() {
		uint32_t index;
		if (!freeEntities_.empty()) {
			index = freeEntities_.back();
			freeEntities_.pop_back();
		} else {
			index = static_cast<uint32_t>(slots_.size());
			slots_.emplace_back();
		}

		slots_[index].alive = true;
		return CreateEntity(index, slots_[index].generation);
	}

	/// @brief エンティティの破棄
	/// @param entity 破棄するエンティティID
	void DestroyEntity(Entity entity) {
		if (!IsEntityAlive(entity)) {
			return;
		}

		const uint32_t index = GetIndex(entity);
		for (auto &pool : pools_) {
			if (pool) {
				pool->RemoveComponent(index);
			}
		}

		slots_[index].alive = false;
		if (slots_[index].generation == std::numeric_limits<uint32_t>::max()) {
			return;
		}

		++slots_[index].generation;
		freeEntities_.emplace_back(index);
	}

	/// @brief コンポーネントの登録
	/// @tparam T コンポーネントの型
	template<typename T>
	void RegisterComponent() {
		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size()) {
			pools_.resize(typeId + 1);
		}
		if (!pools_[typeId]) {
			pools_[typeId] = std::make_unique<ComponentPool<T>>();
		}
	}

	/// @brief コンポーネントの追加
	/// @tparam T コンポーネントの型
	/// @param entity エンティティ
	/// @param component コンポーネント
	template<typename T>
	void AddComponent(Entity entity, const T &component) {
		if (!IsEntityAlive(entity)) {
			return;
		}

		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size()) {
			pools_.resize(typeId + 1);
		}

		if (!pools_[typeId]) {
			pools_[typeId] = std::make_unique<ComponentPool<T>>();
		}

		const uint32_t index = GetIndex(entity);
		static_cast<ComponentPool<T> *>(pools_[typeId].get())->AddComponent(index, component);
	}

	/// @brief コンポーネントの追加（デフォルトコンストラクタ版）
	/// @tparam T コンポーネントの型
	/// @param entity エンティティ
	template<typename T>
	void AddComponent(Entity entity) {
		if (!IsEntityAlive(entity)) {
			return;
		}

		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size()) {
			pools_.resize(typeId + 1);
		}

		if (!pools_[typeId]) {
			pools_[typeId] = std::make_unique<ComponentPool<T>>();
		}

		const uint32_t index = GetIndex(entity);
		pools_[typeId]->AddComponent(index);
	}

	/// @brief コンポーネントの削除
	/// @tparam T コンポーネントの型
	/// @param entity エンティティ
	template<typename T>
	void RemoveComponent(Entity entity) {
		if (!IsEntityAlive(entity)) {
			return;
		}

		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size() || !pools_[typeId]) {
			return;
		}

		const uint32_t index = GetIndex(entity);
		pools_[typeId]->RemoveComponent(index);
	}

	/// @brief コンポーネントの取得
	/// @tparam T コンポーネントの型
	/// @param entity エンティティ
	/// @return コンポーネントへのポインタ、存在しない場合はnullptrを返す
	template<typename T>
	T *GetComponent(Entity entity) {
		if (!IsEntityAlive(entity)) {
			return nullptr;
		}

		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size() || !pools_[typeId]) {
			return nullptr;
		}

		const uint32_t index = GetIndex(entity);
		return static_cast<ComponentPool<T>*>(pools_[typeId].get())->GetComponent(index);
	}

	/// @brief コンポーネントの有無を確認
	/// @tparam T コンポーネントの型
	/// @param entity エンティティ
	/// @return コンポーネントが存在する場合はtrueを返す
	template<typename T>
	bool HasComponent(Entity entity) const {
		if (!IsEntityAlive(entity)) {
			return false;
		}

		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size() || !pools_[typeId]) {
			return false;
		}

		const uint32_t index = GetIndex(entity);
		return pools_[typeId]->HasComponent(index);
	}

	/// @brief 指定した型IDのコンポーネントを追加
	/// @param typeId 型ID
	/// @param entity エンティティ
	void AddComponentById(size_t typeId, Entity entity) {
		if (!IsEntityAlive(entity)) {
			return;
		}

		if (typeId >= pools_.size() || !pools_[typeId]) {
			return;
		}

		const uint32_t index = GetIndex(entity);
		pools_[typeId]->AddComponent(index);
	}

	/// @brief 指定した型IDのコンポーネントを削除
	/// @param typeId 型ID
	/// @param entity エンティティ
	void RemoveComponentById(size_t typeId, Entity entity) {
		if (!IsEntityAlive(entity)) {
			return;
		}

		if (typeId >= pools_.size() || !pools_[typeId]) {
			return;
		}

		const uint32_t index = GetIndex(entity);
		pools_[typeId]->RemoveComponent(index);
	}

	/// @brief 指定した型IDのコンポーネントの有無を確認
	/// @param typeId 型ID
	/// @param entity エンティティ
	/// @return コンポーネントが存在する場合はtrueを返す
	bool HasComponentById(size_t typeId, Entity entity) const {
		if (!IsEntityAlive(entity)) {
			return false;
		}

		if (typeId >= pools_.size() || !pools_[typeId]) {
			return false;
		}

		const uint32_t index = GetIndex(entity);
		return pools_[typeId]->HasComponent(index);
	}

	/// @brief 全ての生存しているエンティティの配列を取得
	/// @return 生存しているエンティティの配列
	std::vector<Entity> GetAllAliveEntities() const {
		std::vector<Entity> result;
		result.reserve(slots_.size());
		for (uint32_t index = 0; index < slots_.size(); ++index) {
			if (slots_[index].alive) {
				result.emplace_back(CreateEntity(index, slots_[index].generation));
			}
		}
		return result;
	}

	/// @brief 指定したコンポーネントを持つ全ての生存しているエンティティの配列を取得
	/// @tparam T コンポーネントの型
	/// @return 生存しているエンティティの配列、存在しない場合は空の配列を返す
	template<typename T>
	std::vector<Entity> GetAllAliveEntitiesWithComponent() const {
		std::vector<Entity> result;
		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size() || !pools_[typeId]) {
			return result;
		}

		const std::vector<uint32_t> &indices = pools_[typeId]->GetEntityIndices();
		result.reserve(indices.size());
		for (uint32_t index : indices) {
			if (index < slots_.size() && slots_[index].alive) {
				result.emplace_back(CreateEntity(index, slots_[index].generation));
			}
		}
		return result;
	}

	/// @brief 指定したコンポーネントの数を取得
	/// @tparam T コンポーネントの型
	/// @return コンポーネントの数
	template<typename T>
	size_t GetComponentCount() const {
		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size() || !pools_[typeId]) {
			return 0;
		}
		return pools_[typeId]->GetSize();
	}

	/// @brief 指定したコンポーネントをクリア
	/// @tparam T コンポーネントの型
	template<typename T>
	void ClearComponent() {
		size_t typeId = GetTypeId<T>();
		if (typeId >= pools_.size() || !pools_[typeId]) return;
		pools_[typeId]->ClearComponent();
	}

	/// @brief 指定したコンポーネントを持つ全てのエンティティに対して関数を実行する
	/// @tparam Require 必須コンポーネントの型
	/// @tparam Exclude 除外コンポーネントの型
	/// @tparam Func 関数の型
	/// @param func 実行する関数
	template<typename... Require, typename... Exclude, typename Func>
	void ForEach(Func &&func, exclude<Exclude...> = {}) {
		IComponentPool *smallest = nullptr;
		size_t minSize = SIZE_MAX;
		bool valid = true;

		// 最小のコンポーネントプールを見つける
		(([&] {
			size_t typeId = GetTypeId<Require>();
			if (typeId >= pools_.size() || !pools_[typeId]) {
				valid = false;
				return;
			}

			size_t size = pools_[typeId]->GetSize();
			if (size < minSize) {
				minSize = size;
				smallest = pools_[typeId].get();
			}
			}()), ...);

		if (!smallest || !valid) return;

		// 最小のコンポーネントプールのエンティティに対して関数を実行する
		for (uint32_t index : smallest->GetEntityIndices()) {
			// エンティティを作成
			Entity entity = CreateEntity(index, slots_[index].generation);

			// 必須コンポーネントを全て持っているか確認
			if (!(HasComponent<Require>(entity) && ...)) continue;

			// 除外コンポーネントを持っていないか確認
			if ((HasComponent<Exclude>(entity) || ...)) continue;

			// 関数を実行
			func(entity, GetComponent<Require>(entity)...);
		}
	}

	/// @brief 指定したコンポーネントを持つ全てのエンティティに対して新しいコンポーネントを追加する
	/// @tparam Add 追加するコンポーネントの型
	/// @tparam Require 必須コンポーネントの型
	template <typename Add, typename Require>
	void AddComponentToAll() {
		const auto entities = GetAllAliveEntitiesWithComponent<Require>();
		for (Entity entity : entities) {
			if (HasComponent<Require>(entity)) {
				AddComponent<Add>(entity);
			}
		}
	}

	/// @brief 型IDの取得
	/// @tparam T コンポーネントの型
	/// @return 型ID
	template<typename T>
	static size_t GetTypeId() {
		static size_t id = GenerateTypeId();
		return id;
	}

private:
	/// @brief エンティティスロット
	struct EntitySlot final {
		uint32_t generation = 0;	// 世代
		bool alive = false;			// 生存フラグ
	};

	std::vector<EntitySlot> slots_;							// エンティティスロットの配列
	std::vector<uint32_t> freeEntities_;					// フリーエンティティの配列
	std::vector<std::unique_ptr<IComponentPool>> pools_;	// コンポーネントプールの配列
	static inline constexpr uint32_t kIndexMask = 0xFFFFFFFF;	// インデックスを取得するためのマスク

	/// @brief エンティティのインデックスを取得
	/// @param entity エンティティID
	/// @return エンティティのインデックス
	constexpr uint32_t GetIndex(Entity entity) const {
		return static_cast<uint32_t>(entity & kIndexMask);
	}

	/// @brief エンティティの世代を取得
	/// @param entity エンティティID
	/// @return エンティティの世代
	constexpr uint32_t GetGeneration(Entity entity) const {
		return static_cast<uint32_t>(entity >> 32);
	}

	/// @brief エンティティを作成
	/// @param index エンティティのインデックス
	/// @param generation エンティティの世代
	/// @return 作成されたエンティティID
	constexpr Entity CreateEntity(uint32_t index, uint32_t generation) const {
		return (static_cast<Entity>(generation) << 32) | index;
	}

	/// @brief エンティティが生存しているか確認
	/// @param entity 確認するエンティティID
	/// @return 生存している場合はtrueを返す
	bool IsEntityAlive(Entity entity) const {
		const uint32_t index = GetIndex(entity);
		return index < slots_.size() && slots_[index].alive && slots_[index].generation == GetGeneration(entity);
	}

	/// @brief 型IDの生成
	/// @return 生成された型ID
	static size_t GenerateTypeId() {
		static size_t counter = 0;
		return counter++;
	}
};