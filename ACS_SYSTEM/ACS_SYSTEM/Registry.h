#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <typeindex>
#include <memory>

#include "EntityManager.h"
#include "StorageComponent.h"

namespace ECS
{
	class Registry
	{
	private:
		std::unordered_map<std::type_index, std::unique_ptr<ISparseSet>> storages;
		EntityManager Manager;
		
	public:
		Entity Create()
		{
			return Manager.Create();
		}

		void Destroy(Entity ID)
		{	
			for (auto& pair : storages)
			{
				pair.second->remove(ID);
			}
			Manager.destroy(ID);
		}

		template <typename T>
		void Add(Entity ID, const T& Value )
		{
			auto key = storages.find(typeid(T));
			if (key == storages.end())
			{
				AddComponent<T>();
				key = storages.find(typeid(T));
			}
			SparseSet<T>& component = static_cast<SparseSet<T>&>(*key->second.get());
			component.add(ID, Value);
		}

		template<typename T>
		void AddComponent()
		{
			storages[typeid(T)] = std::make_unique<SparseSet<T>>();
		}

		template <typename T>
		SparseSet<T>& get()
		{
			auto key = storages.find(typeid(T));
			assert(key != storages.end(), "there are no component data");
			return static_cast<SparseSet<T>&>(*storages[typeid(T)].get());
		}

		template <typename T>
		T& get(Entity ID)
		{
			auto key = storages.find(typeid(T));
			assert(key != storages.end(), "there are no component data");
			SparseSet<T>& Storage = static_cast<SparseSet<T>&>(*storages[typeid(T)].get());
			return Storage.get(ID);
		}
	};
}