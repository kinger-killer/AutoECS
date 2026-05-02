#pragma once
#include <vector>                        
#include <cassert>                
#include <utility> 
#include <typeindex> 

#include "Entity.h"

namespace ECS
{
    struct ISparseSet
    {
        virtual ~ISparseSet() = default;
        virtual void remove(Entity e) = 0;
    };

    template <typename T>
    class SparseSet : public ISparseSet
    {          //class to easly & automaticly storage Entity's components & their value    
    public:
        bool has(Entity e) const {
            if (e >= sparse_.size()) return false;
            size_t i = sparse_[e];
            return i < dense_.size() && dense_[i] == e;        // checking if both (sparse and dense) of the component's entities storage this entity and point to each other's indices 
        }

        T& get(Entity e) {
            assert(has(e) && "SparseSet::get called for missing component");
            return data_[sparse_[e]];
        }

        const T& get(Entity e) const {
            assert(has(e) && "SparseSet::get called for missing component");
            return data_[sparse_[e]];
        }

        void add(Entity e, const T& value) {
            if (has(e)) {                                      // checking if storage alredy have this entity
                data_[sparse_[e]] = std::move(value);          // if it have, just update the value
                return;
            }
            // kinda else
            ensure_sparse_size_(e);                            // increasing the sparse storage if his size is less then new entity id
            sparse_[e] = dense_.size();                        // setting the sparse's pointing at the dense's index
            dense_.push_back(e);                               // pushing the data index as a value to dense storage
            data_.push_back(std::move(value));                 // getting the value
        }

        void remove(Entity e) {
            if (!has(e)) return;                               // simple check if this entity exist in the list

            size_t i = sparse_[e];                             // getting the dense's index we need
            size_t last = dense_.size() - 1;                   // getting the last entity
            Entity lastEntity = dense_[last];

            dense_[i] = lastEntity;                            // moving the last entity into the place of the removed one
            data_[i] = std::move(data_[last]);                 // moving his value 
            sparse_[lastEntity] = i;                           // chenging the pointing value to the currect one

            dense_.pop_back();
            data_.pop_back();

        }

        void clear() {
            dense_.clear();                                    // just clear all
            data_.clear();
            sparse_.clear();
        }

        size_t size() const {                                  // public getter of the storage size
            return dense_.size();
        }

        const std::vector<Entity>& dense_entities() const {     // public getter of the all entities we surve (of curse as constant)
            return dense_;
        }

        std::vector<T>& dense_data() {                          // public getter of all of the data 
            return data_;
        }

        const std::vector<T>& dense_data() const {
            return data_;
        }

    private:
        void ensure_sparse_size_(Entity e) {                    // increasing the sparse storage if his size is less then new entity id
            if (e >= sparse_.size())
                sparse_.resize(static_cast<size_t>(e) + 1);
        }

        std::vector<T> data_;                                   // all of the value data
        std::vector<Entity> dense_;                             // dense storage: index = data index , value = Entity id        
        std::vector<size_t> sparse_;                            // sparse storage: index = entity id , value = dense storage data of the same Entity
    };
}