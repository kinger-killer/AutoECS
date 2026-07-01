#pragma once

#include <vector>
#include <cassert>
#include <utility>
#include <type_traits>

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

    //=================================================================
    // 1. BASE TEMPLATE (For regular components with data)
    //=================================================================
    template <typename T, typename Enable = void>
    class SparseSet : public ISparseSet
    {
    public:

        // Returns true if entity owns component T.
        bool has(Entity e) const
        {
            if (e >= sparse_.size())
                return false;

            std::size_t denseIndex = sparse_[e];
            return denseIndex < dense_.size() && dense_[denseIndex] == e;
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
            If the entity already owns this component, the existing value is overwritten.
        */
        template<typename... Args>
        T& emplace(Entity e, Args&&... args)
        {
            if (has(e))
            {
                T& component = data_[sparse_[e]];
                component = T(std::forward<Args>(args)...);
                return component;
            }

            ensure_sparse_size_(e);

            sparse_[e] = dense_.size();
            dense_.push_back(e);
            data_.emplace_back(std::forward<Args>(args)...);

            return data_.back();
        }

        /*
            Removes component using swap-and-pop.
            Complexity: O(1)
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
            sparse_[e] = 0;
        }

        void clear()
        {
            dense_.clear();
            data_.clear();
            sparse_.clear();
        }

        std::size_t size() const { return dense_.size(); }
        const std::vector<Entity>& dense_entities() const { return dense_; }

        std::vector<T>& dense_data() { return data_; }
        const std::vector<T>& dense_data() const { return data_; }

    private:
        // Ensures sparse array can store entity index.
        void ensure_sparse_size_(Entity e)
        {
            if (e >= sparse_.size())
                sparse_.resize(static_cast<std::size_t>(e) + 1);
        }

        std::vector<T> data_;
        std::vector<Entity> dense_;
        std::vector<std::size_t> sparse_;
    };

    //=================================================================
    // 2. PARTIAL SPECIALIZATION (Optimized for empty components / tags)
    //=================================================================
    template <typename T>
    class SparseSet<T, std::enable_if_t<std::is_empty_v<T>>> : public ISparseSet
    {
    public:

        bool has(Entity e) const
        {
            if (e >= sparse_.size())
                return false;

            std::size_t denseIndex = sparse_[e];
            return denseIndex < dense_.size() && dense_[denseIndex] == e;
        }

        
        T& get(Entity e) = delete;
        const T& get(Entity e) const = delete;
        template<typename... Args>
        void emplace(Entity e, Args&&...) 
        {
            if (has(e))
                return;

            ensure_sparse_size_(e);

            sparse_[e] = dense_.size();
            dense_.push_back(e);
        }
        /*
            Removes the entity from tracking.
            No data swaps needed since no component data is stored.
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
                sparse_[lastEntity] = removedIndex;
            }

            dense_.pop_back();
            sparse_[e] = 0;
        }

        void clear()
        {
            dense_.clear();
            sparse_.clear();
        }

        std::size_t size() const { return dense_.size(); }
        const std::vector<Entity>& dense_entities() const { return dense_; }

        // Tag components do not store component data.
        std::vector<T>& dense_data() = delete;
        const std::vector<T>& dense_data() const = delete;

    private:
        void ensure_sparse_size_(Entity e)
        {
            if (e >= sparse_.size())
                sparse_.resize(static_cast<std::size_t>(e) + 1);
        }

        // std::vector<T> data_ is omitted to eliminate memory overhead for tags.
        std::vector<Entity> dense_;
        std::vector<std::size_t> sparse_;
    };
}