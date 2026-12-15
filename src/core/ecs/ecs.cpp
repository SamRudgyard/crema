#include "ecs.hpp"

ECS::ECS()
{
    entities.push_back(EntityContainer()); // By default, EntityContainer is INVALID_ENTITY
}

Entity ECS::createEntity()
{
    if (entityCount >= MAX_ENTITIES) {
        Console::get().error("[ECS::createEntity] Cannot create more than " + std::to_string(MAX_ENTITIES) + " entities.");
    }

    const unsigned int nEntities = entities.size();
    Entity entity;

    if (availableEntities.empty()) {
        // Append a new entity
        if (nEntities >= MAX_ENTITIES) {
            Console::get().error("[ECS::createEntity] Entity slot limit reached.");
        }
        entity = nEntities;
    } else {
        // Reuse an available slot
        entity = availableEntities.back();
        availableEntities.pop_back();
    }

    EntityContainer entityContainer;
    entityContainer.entity = entity;
    entityContainer.isAlive = true;
    entityContainer.mask = {};

    if (entity >= nEntities) {
        entities.push_back(entityContainer);
    } else {
        entities[entity] = entityContainer;
    }

    entityCount++;

    return entity;
}

void ECS::destroyEntity(Entity entity)
{
    validateEntity(entity);

    for (auto& [type, componentSet] : components) {
        const ComponentType componentID = typeToID.at(type);

        if (entities[entity].mask.test(componentID)) {
            componentSet->removeComponent(entity);
        }
    }

    entities[entity].mask.reset();
    entities[entity].isAlive = false;

    availableEntities.push_back(entity);

    entityCount--;
}

bool ECS::isAlive(Entity entity) const noexcept
{
    return entity < entities.size() && entities[entity].isAlive;
}

void ECS::validateEntity(Entity entity) const
{
    if (isAlive(entity)) {
        return;
    }

    Console::get().error("[ECS] Entity ID '" + std::to_string(entity) + "' is not alive.");
}
