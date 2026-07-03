# AutoECS

**AutoECS** is a small header-only Entity Component System library for modern C++.

The goal of AutoECS is to provide a simple, readable, and lightweight ECS core that can be used in small game projects, experiments, and custom game-development tools.

This project is currently in early development.

---

## Features

* Header-only library
* Modern C++ support
* Entity creation and destruction
* Sparse Set based component storage
* Automatic tag component optimization
* Type-safe component access
* Fast component lookup
* Simple `Registry` API
* CMake integration
* Easy usage through `FetchContent`

---

## Installation

AutoECS is a header-only CMake library.

The recommended way to use it is through `FetchContent`.

```cmake
include(FetchContent)

FetchContent_Declare(
    AutoECS
    GIT_REPOSITORY https://gitlab.com/cpp_gamedev_toolkit/AutoECS.git
    GIT_TAG v0.1.4
)

FetchContent_MakeAvailable(AutoECS)

target_link_libraries(MyGame PRIVATE
    AutoECS::AutoECS
)
```

If the namespaced target is not available in your local version, use:

```cmake
target_link_libraries(MyGame PRIVATE
    AutoECS
)
```
### Completed CMake Example

Example `CMakeLists.txt` for a small game project:

```cmake
cmake_minimum_required(VERSION 3.20)

project(MyGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    AutoECS
    GIT_REPOSITORY https://gitlab.com/cpp_gamedev_toolkit/AutoECS.git
    GIT_TAG v0.1.4
)

FetchContent_MakeAvailable(AutoECS)

add_executable(MyGame
    src/GameMain.cpp
)

target_link_libraries(MyGame PRIVATE
    AutoECS::AutoECS
)
```

---

## Quick Start

```cpp
#include <AutoECS/AutoECS.h>

struct Position
{
    float x;
    float y;
};

struct Velocity
{
    float x;
    float y;
};


int main()
{
    ECS::Registry registry;

    auto entity = registry.Create();

    registry.Add<Position>(entity, 10.f, 20.f);
    registry.Add<Velocity>(entity, 1.f, 0.f);

    auto& position = registry.Get<Position>(entity);
    auto& velocity = registry.Get<Velocity>(entity);

    position.x += velocity.x;
    position.y += velocity.y;

    registry.Destroy(entity);

    return 0;
}
```

---

## Basic Concepts

### Entity

An entity is a lightweight identifier.

```cpp
ECS::Entity entity = registry.Create();
```

Entities do not store data directly.
Data is stored in components.

---

### Component

A component is a regular C++ type.

```cpp
struct Health
{
    int value = 100;
};
```

Components are attached to entities:

```cpp
registry.Add<Health>(entity, 100);
```

---
### Tag Component

A tag component is an empty component used only to mark an entity.

In AutoECS, **any empty component type is automatically treated as a tag component**. Tag components do not allocate storage for component data.

```cpp
struct PlayerTag {};

registry.Add<PlayerTag>(entity);

if (registry.Has<PlayerTag>(entity))
{
    // entity is marked as a player
}
```

---
### System

A system is a piece of logic that operates on entities with a specific set of components.

To create a system, inherit from `ECS::ISystem` and override `Tick()`.

For example, a movement system may process all entities that have both `Position` and `Velocity` components:

```cpp
class MovementSystem : public ECS::ISystem
{
public:
    void Tick(float deltaTime) override
    {
        for (ECS::Entity entity : GetRegistry().View<Position, Velocity>())
        {
            auto& position = GetRegistry().Get<Position>(entity);
            auto& velocity = GetRegistry().Get<Velocity>(entity);

            position.x += velocity.x * deltaTime;
            position.y += velocity.y * deltaTime;
        }
    }
};
```
Systems can access the Registry through the protected `GetRegistry()` function.


#### BeginPlay

Override `BeginPlay()` if your system requires one-time initialization.

Always call the base implementation first.

```cpp
class SpawnSystem : public ECS::ISystem
{
public:
    void BeginPlay(ECS::Registry& registry) override
    {
        ISystem::BeginPlay(registry);

        // initialization...
    }
};
```

#### Registering systems

Systems must be added before the game starts.

```cpp
registry.AddSystem<MovementSystem>();
registry.AddSystem<SpawnSystem>();
```

Calling `AddSystem()` after `BeginPlay()` is not allowed.
#### Game loop

`BeginPlay()` is called automatically on the first `Tick()` if it has not been called manually.

```cpp
while (running)
{
    registry.Tick(deltaTime);
}
```

Alternatively, you can initialize systems explicitly.

```cpp
registry.BeginPlay();

while (running)
{
    registry.Tick(deltaTime);
}
```

---
### Registry

`Registry` is the main interface of AutoECS.

It manages:

* entities;
* component storages;
* component access;
* component removal;
* entity destruction.

Example:

```cpp
ECS::Registry registry;

auto entity = registry.Create();

registry.Add<Health>(entity, 100);

if (registry.Has<Health>(entity))
{
    auto& health = registry.Get<Health>(entity);
    health.value -= 10;
}
```

---

### Sparse Set

AutoECS stores components using a Sparse Set layout.

Each component storage keeps:

* dense entity array;
* sparse entity-to-index mapping;
* dense component data array.

This allows fast component access and removal.

---

## Roadmap

### completed 
* [x] Entity type
* [x] EntityManager
* [x] Sparse Set component storage
* [x] Registry
* [x] Header-only CMake target
* [x] FetchContent support
* [x] Tag components
* [x] Component views
* [x] Multi-component iteration
* [x] Systems

### planned 
* [ ] Query cache
* [ ] Unit tests
* [ ] Examples
* [ ] Documentation pages

---

## Design Goals

AutoECS is designed to be:

* simple;
* readable;
* lightweight;
* easy to integrate;
* suitable for learning and small game projects.

The library does not aim to replace mature ECS.
It is primarily a personal game-development toolkit and an educational ECS implementation.

---

## Requirements

* C++17 or newer
* CMake 3.20 or newer

C++20 is recommended for new projects.

---

## Status

AutoECS is currently experimental.

The API may change while the library is being developed.

---

## License

This project is licensed under the MIT License.
See the LICENSE file for details.
