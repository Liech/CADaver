#pragma once

#include "Polyglot/Node.h"

// Result of a lazy/asynchronous asset detail query returned by AssetSnapshot::getDetails().
class AssetDetailQuery
{
  public:
    AssetDetailQuery();
    AssetDetailQuery(bool success, Polyglot::Node data);
    virtual ~AssetDetailQuery();

    static AssetDetailQuery succeeded(Polyglot::Node data);
    static AssetDetailQuery failed();

    bool                  isSuccess() const;
    const Polyglot::Node& getData() const;

  private:
    bool           success = false;
    Polyglot::Node data;
};
