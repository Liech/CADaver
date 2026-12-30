#pragma once

// Mixin interface marking a Port as a spatial content host whose linked children live in the host's space.
class ContentHost
{
  public:
    ContentHost();
    virtual ~ContentHost() = 0;

    virtual bool isContentHost() const;
};
