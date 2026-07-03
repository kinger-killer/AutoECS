#pragma once

#include <cassert>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <utility>
#include <vector>
#include <type_traits>

#include "detail/EntityManager.h"
#include "detail/ComponentStorage.h"

namespace ECS
{
    class Registry;

    class ISystem
    {
    private: 
        Registry* registry_ =nullptr;
    protected:
        ISystem() = default;
        Registry& GetRegistry()
        {
            assert(registry_ != nullptr &&
                "System is not attached to a Registry. "
                "If you override BeginPlay(), call ISystem::BeginPlay(registry) first.");
            return *registry_;
        }

        const Registry& GetRegistry() const
        {
            assert(registry_ != nullptr &&
                "System is not attached to a Registry. "
                "If you override BeginPlay(), call ISystem::BeginPlay(registry) first.");
            return *registry_;
        }
    public:
        virtual ~ISystem() = default;

        void BeginPlay(Registry& registry) 
        {
            registry_ = &registry;
            OnBeginPlay();
        };
        virtual void OnBeginPlay() {}
        virtual void Tick(float deltaTime) {}
    };

    /*
        Registry is the main ECS access point.

        Responsibilities:
        - create and destroy entities;
        - create component storages when needed;
        - add, get, check and remove components;
        - remove all components of an entity when it is destroyed.

        EntityManager only knows whether an entity exists.
        Component data is stored separately inside SparseSet<T> storages.
    */
    class Registry
    {
    private:
        // One storage per component type.
        // Example:
        //   Position -> SparseSet<Position>
        //   Velocity -> SparseSet<Velocity>
        std::unordered_map<std::type_index, std::unique_ptr<ISparseSet>> storages_;
        std::vector<std::unique_ptr<ISystem>> systems_;

        bool began_ = false;

        // Owns entity IDs and tracks whether entities are alive.
        EntityManager entityManager_;

        /*
            Returns storage for component type T.

            If storage does not exist yet, it is created automatically.
            This allows Add<T>() to work without manually registering component types.
        */
        template <typename T>
        SparseSet<T>& GetStorage()
        {
            const auto type = std::type_index(typeid(T));
            auto it = storages_.find(type);

            if (it == storages_.end()) it = storages_.emplace(type, std::make_unique<SparseSet<T>>()).first;
            

            return static_cast<SparseSet<T>&>(*it->second);
        }

        /*
            Returns storage for component type T.

            Const/read-only version.
            Unlike non-const GetStorage(), this function does not create storage.
            If storage is missing, that means component T was never added.
        */
        template <typename T>
        const SparseSet<T>& GetStorage() const 
        {
            const auto type = std::type_index(typeid(T));
            auto it = storages_.find(type);

            assert(it != storages_.end() && "Component Storage does not exist");

            return static_cast<const SparseSet<T>&>(*it->second);
        }

        template <typename T>
        const std::vector<Entity>& EntitiesWith() const
        {
            static const std::vector<Entity> empty;

            std::type_index type = std::type_index(typeid(T));
            auto it = storages_.find(type);

            if (it == storages_.end())
                return empty;

            return static_cast<const SparseSet<T>*>(it->second.get())->dense_entities();
        }

        template<typename... Components>
        bool AllHas(Entity entity) const
        {
            return (Has<Components>(entity) && ...);
        }

    public:
        // Creates a new entity and returns its ID.
         Entity Create()
        {
            return entityManager_.Create();
        }

        
        /*
            Destroys an entity.

            Important:
            Before freeing the entity ID, Registry removes this entity
            from every existing component storage.

            Otherwise, when the same ID is reused later, the new entity could
            accidentally inherit old components.
        */
         void Destroy(Entity id)
        {
            assert(entityManager_.IsAlive(id) && "Cannot destroy dead or invalid entity");

            for (auto& it : storages_)
            {
                it.second->remove(id);
            }

            entityManager_.Destroy(id);
        }

        // Returns true if the entity currently exists.
         bool IsAlive(Entity id) const
        {
            return entityManager_.IsAlive(id);
        }

         template<typename TSystem>
         void AddSystem()
         {
             static_assert(std::is_base_of_v<ISystem, TSystem>, "TSystem must inherit from ISystem");
             assert(!began_ && "Cannot add system after BeginPlay");

             systems_.push_back(std::make_unique<TSystem>());
         }

         void BeginPlay()
         {
             if (began_) return;
             began_ = true;

             for (auto& system : systems_)
             {
                 system->BeginPlay(*this);
             }
         }
         void Tick(float deltaTime)
         {
             if (!began_) BeginPlay();

             for (auto& system : systems_)
             {
                 system->Tick(deltaTime);
             }
         }

        /*
            Adds or replaces component T for entity id.

            Args are forwarded to SparseSet<T>::emplace().
            Example:

                registry.Add<Position>(entity, 10.f, 20.f);
        */
        template <typename T, typename... Args>
        void Add(Entity id, Args&&... args)
        {
            assert(entityManager_.IsAlive(id) && "Cannot add component to dead or invalid entity");

            SparseSet<T>& storage = GetStorage<T>();
            storage.emplace(id, std::forward<Args>(args)...);
        }

        // Returns true if entity owns component T.
        template <typename T>
        bool Has(Entity id) const
        {
            if (!entityManager_.IsAlive(id))
            {
                return false;
            }

            const std::type_index type = std::type_index(typeid(T));
            auto it = storages_.find(type);

            if (it == storages_.end())
            {
                return false;
            }

            const auto& storage = static_cast<const SparseSet<T>&>(*it->second);
            return storage.has(id);
        }

        // Returns mutable component T owned by entity id.
        template <typename T>
        T& Get(Entity id)
        {
            assert(entityManager_.IsAlive(id) && "Cannot get component from dead or invalid entity");
            static_assert(!std::is_empty_v<T>, "Registry::T& Get(Entity id) cannot be used with tag components");

            SparseSet<T>& storage = GetStorage<T>();
            return storage.get(id);
        }

        // Returns read-only component T owned by entity id.
        template <typename T>
        const T& Get(Entity id) const
        {
            assert(entityManager_.IsAlive(id) && "Cannot get component from dead or invalid entity");
            static_assert(!std::is_empty_v<T>, "Registry::const T& Get(Entity id) cannot be used with tag components");

            const SparseSet<T>& storage = GetStorage<T>();
            return storage.get(id);
        }

        // Removes component T from entity id. Does nothing if the component is missing.
        template <typename T>
        void Remove(Entity id)
        {
            assert(entityManager_.IsAlive(id) && "Cannot remove component from dead or invalid entity");

            const std::type_index type = std::type_index(typeid(T));
            auto it = storages_.find(type);

            if (it == storages_.end())
            {
                return;
            }

            auto& storage = static_cast<SparseSet<T>&>(*it->second);
            storage.remove(id);
        }

        template<typename First, typename... Rest>
        std::vector<Entity> View() const
        {
            std::vector<Entity> result;

            const std::vector<Entity>* smallest = &EntitiesWith<First>();

            auto tryPickSmaller = [&]<typename T>()
            {
                const auto& entities = EntitiesWith<T>();

                if (entities.size() < smallest->size())
                    smallest = &entities;
            };

            (tryPickSmaller.template operator()<Rest>(), ...);

            result.reserve(smallest->size());

            for (Entity entity : *smallest)
            {
                if (AllHas<First, Rest...>(entity))
                    result.push_back(entity);
            }

            return result;
        }
    };
}
