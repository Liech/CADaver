#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

namespace CADacomb
{
    class GUID;
}

class UndoContainer;

class GatedDatabase;

// Manages undo and redo command history stacks with step and memory capacity limits.
class UndoStack final
{
  public:
    UndoStack(GatedDatabase& gatedDatabase);
    virtual ~UndoStack();

    void push(std::unique_ptr<UndoContainer> container);

    bool canUndo() const;
    bool canRedo() const;

    void undo();
    void redo();

    void clear();

    size_t getMaxSteps() const;
    void   setMaxSteps(size_t steps);

    size_t getMaxMemoryBytes() const;
    void   setMaxMemoryBytes(size_t bytes);

    size_t getTotalMemoryBytes() const;

    const std::vector<std::unique_ptr<UndoContainer>>& getUndoHistory() const;
    const std::vector<std::unique_ptr<UndoContainer>>& getRedoHistory() const;

    void setOnUndoCallback(std::function<void()> callback);

  private:
    void prune();
    bool isZeroGuid(const CADacomb::GUID& guid) const;

    GatedDatabase&                              gatedDatabase;
    std::vector<std::unique_ptr<UndoContainer>> undoHistory;
    std::vector<std::unique_ptr<UndoContainer>> redoHistory;
    std::function<void()>                       onUndoCallback;
    size_t                                      maxSteps       = 32;
    size_t                                      maxMemoryBytes = 1024ULL * 1024ULL * 1024ULL;
};
