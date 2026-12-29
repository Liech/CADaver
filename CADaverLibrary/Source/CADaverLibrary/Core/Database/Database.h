#pragma once

#include "Core/Database/Project.h"
#include "Physics/PhysicsSimulation.h"

// Headless database holding project and physics simulation, guarded by GatedDatabase.
class Database final
{
  public:
    Database();
    virtual ~Database();

    Project&       getProject();
    const Project& getProject() const;

    PhysicsSimulation&       getPhysicsSimulation();
    const PhysicsSimulation& getPhysicsSimulation() const;

    double getCurrentTime() const;
    void   setCurrentTime(double time);

  private:
    Project           project;
    PhysicsSimulation physicsSimulation;
    double            currentTime = 0.0;
};
