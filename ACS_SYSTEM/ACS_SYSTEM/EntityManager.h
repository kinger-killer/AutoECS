#pragma once
#include <vector>
#include <cassert> 

#include "Entity.h"

namespace ECS
{
	class EntityManager
	{
	private:
		Entity next_ = 0;
		std::vector<Entity> freeList_;
		std::vector<bool> alive_;
	public:
		Entity Create()
		{
			if (!freeList_.empty())
			{
				Entity e = freeList_.back();
				freeList_.pop_back();
				alive_[e] = true;
				return e;
			}
			alive_.push_back(true);
			return next_++;
		}

		bool IsAlive(Entity id) const
		{
			return id < alive_.size() && alive_[id];
		}

		void Destroy(Entity id)
		{
			assert(id < next_ && "Entity was never created");
			assert(IsAlive(id) && "The entity had beed deleted already");
			alive_[id] = false;
			freeList_.push_back(id);
		}
	};
}