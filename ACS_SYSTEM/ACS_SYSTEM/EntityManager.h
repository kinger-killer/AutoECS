#pragma once
#include <vector>

#include "Entity.h"

namespace ECS
{
	class EntityManager
	{
	private:
		Entity next_ = 0;
		std::vector<Entity> freeList_;
	public:
		Entity Create()
		{
			if (!freeList_.empty())
			{
				Entity e = freeList_.back();
				freeList_.pop_back();
				return e;
			}

			return next_++;
		}

		void destroy(Entity ID)
		{
			freeList_.push_back(ID);
		}
	};
}