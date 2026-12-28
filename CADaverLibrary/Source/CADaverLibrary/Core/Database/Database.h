#pragma once

#include "Core/Database/Project.h"
#include "Physics/PhysicsSimulation.h"
#include "Workspace/Selection/Selection.h"

// Headless database holding project, selection, and physics simulation, guarded by GatedDatabase.
class Database
{
  public:
    Database();
    virtual ~Database();

    Project&       getProject();
    const Project& getProject() const;

    Selection&       getSelection();
    const Selection& getSelection() const;

    PhysicsSimulation&       getPhysicsSimulation();
    const PhysicsSimulation& getPhysicsSimulation() const;

    double getCurrentTime() const;
    void   setCurrentTime(double time);

  private:
    Project           project;
    Selection         selection;
    PhysicsSimulation physicsSimulation;
    double            currentTime = 0.0;
};
