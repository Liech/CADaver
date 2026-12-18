#pragma once

#include "Physics/PhysicsSimulation.h"
#include "Workspace/Preferences/Preferences.h"
#include "Core/Database/Project.h"
#include "Workspace/Selection/Selection.h"

// Headless database holding project, preferences, selection, and physics simulation, guarded by GatedDatabase.
class Database
{
  public:
    Database();
    virtual ~Database();

    Project&       getProject();
    const Project& getProject() const;

    Preferences&       getPreferences();
    const Preferences& getPreferences() const;

    Selection&       getSelection();
    const Selection& getSelection() const;

    PhysicsSimulation&       getPhysicsSimulation();
    const PhysicsSimulation& getPhysicsSimulation() const;

    double getCurrentTime() const;
    void   setCurrentTime(double time);

  private:
    Project           project;
    Preferences       preferences;
    Selection         selection;
    PhysicsSimulation physicsSimulation;
    double            currentTime = 0.0;
};
