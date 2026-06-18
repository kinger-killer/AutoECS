#pragma once

#include <vector>
#include <cassert>
#include <utility>

#include "Entity.h"

namespace ECS
{
    /*
        Base interface for all component storages.

        Registry stores component storages through ISparseSet pointers,
        allowing removal of components without knowing their type.
    */
    struct ISparseSet
    {
        virtual ~ISparseSet() = default;
        virtual void remove(Entity e) = 0;
    };

    /*
        Sparse Set implementation.

        Layout:

            sparse_[entity] -> dense index

            dense_[index]   -> entity

            data_[index]    -> component

        Example:

            Entity 5 owns Position

            sparse_[5] = 2
            dense_[2]  = 5
            data_[2]   = Position(...)
    */
    template <typename T>
    class SparseSet : public ISparseSet
    {
    public:

        // Returns true if entity owns component T.
        bool has(Entity e) const
        {
            if (e >= sparse_.size())
                return false;

            std::size_t denseIndex = sparse_[e];

            return denseIndex < dense_.size()
                && dense_[denseIndex] == e;
        }

        // Returns mutable reference to component.
        T& get(Entity e)
        {
            assert(has(e) && "SparseSet::get called for missing component");

            return data_[sparse_[e]];
        }

        // Returns read-only reference to component.
        const T& get(Entity e) const
        {
            assert(has(e) && "SparseSet::get called for missing component");

            return data_[sparse_[e]];
        }

        /*
        Creates or replaces a component for the given entity.

        If the entity already owns this component,
        the existing component is overwritten.

        Otherwise a new component is constructed directly
        inside the storage using the provided constructor arguments.

        Example:

            storage.emplace(entity, 10.f, 20.f);

        is equivalent to:

            Position(10.f, 20.f);
        */
        template<typename... Args>
        T& emplace(Entity e, Args&&... args)
        {
            // Entity already owns component T.
            // Replace the existing value.
            if (has(e))
            {
                T& component = data_[sparse_[e]];

                component = T(std::forward<Args>(args)...);

                return component;
            }

            // Make sure sparse array is large enough
            // to store entity index.
            ensure_sparse_size_(e);

            // Store mapping:
            //
            // entity -> dense index
            sparse_[e] = dense_.size();

            // Store entity in dense array.
            dense_.push_back(e);

            // Construct component directly inside storage.
            data_.emplace_back(std::forward<Args>(args)...);

            return data_.back();
        }

        /*
            Removes component using swap-and-pop.

            Complexity: O(1)

            The last element is moved into the removed slot,
            then the tail element is popped.
        */
        void remove(Entity e) override
        {
            if (!has(e))
                return;

            std::size_t removedIndex = sparse_[e];
            std::size_t lastIndex = dense_.size() - 1;

            if (removedIndex != lastIndex)
            {
                Entity lastEntity = dense_[lastIndex];

                dense_[removedIndex] = lastEntity;
                data_[removedIndex] = std::move(data_[lastIndex]);

                sparse_[lastEntity] = removedIndex;
            }

            dense_.pop_back();
            data_.pop_back();
            // Optional: reset mapping for debugging purposes.
            sparse_[e] = 0;
        }

        void clear()
        {
            dense_.clear();
            data_.clear();
            sparse_.clear();
        }

        std::size_t size() const
        {
            return dense_.size();
        }

        const std::vector<Entity>& dense_entities() const
        {
            return dense_;
        }

        std::vector<T>& dense_data()
        {
            return data_;
        }

        const std::vector<T>& dense_data() const
        {
            return data_;
        }

    private:

        // Ensures sparse array can store entity index.
        void ensure_sparse_size_(Entity e)
        {
            if (e >= sparse_.size())
            {
                sparse_.resize(static_cast<std::size_t>(e) + 1);
            }
        }

    private:

        // Component data.
        std::vector<T> data_;

        // Maps dense index -> entity.
        std::vector<Entity> dense_;

        // Maps entity -> dense index.
        std::vector<std::size_t> sparse_;
    };
}