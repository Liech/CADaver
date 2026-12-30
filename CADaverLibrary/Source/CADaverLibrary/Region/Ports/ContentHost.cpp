#include "Region/Ports/ContentHost.h"

ContentHost::ContentHost() {}

ContentHost::~ContentHost() {}

bool ContentHost::isContentHost() const
{
    return true;
}

#ifdef ISTESTPROJECT
#include <catch2/catch_test_macros.hpp>

class StaticContentHostMock final : public ContentHost
{
  public:
    StaticContentHostMock();
    virtual ~StaticContentHostMock();
};

StaticContentHostMock::StaticContentHostMock() {}

StaticContentHostMock::~StaticContentHostMock() {}

class DynamicContentHostMock final : public ContentHost
{
  public:
    explicit DynamicContentHostMock(bool enabled);
    virtual ~DynamicContentHostMock();

    bool isContentHost() const override;
    void setEnabled(bool newEnabled);

  private:
    bool enabled = false;
};

DynamicContentHostMock::DynamicContentHostMock(bool initialEnabled)
  : enabled(initialEnabled)
{
}

DynamicContentHostMock::~DynamicContentHostMock() {}

bool DynamicContentHostMock::isContentHost() const
{
    return enabled;
}

void DynamicContentHostMock::setEnabled(bool newEnabled)
{
    enabled = newEnabled;
}

TEST_CASE("ContentHost/StaticAndDynamicBehavior")
{
    StaticContentHostMock staticHost;
    CHECK(staticHost.isContentHost());

    DynamicContentHostMock dynamicHost(false);
    CHECK_FALSE(dynamicHost.isContentHost());
    dynamicHost.setEnabled(true);
    CHECK(dynamicHost.isContentHost());
}
#endif
