#pragma once

#include "CADacomb/Core/Util/GUID.h"
#include "Windows/Window.h"

#include <atomic>
#include <memory>
#include <string>

// UI window providing a multi-language script editor and runner for commands.
class ScriptWindow final : public Window
{
  public:
    ScriptWindow();
    virtual ~ScriptWindow();

    virtual std::string getType() const override;
    virtual std::string getDescription() const override;
    virtual void        render() override;

    void               setScript(const std::string& script);
    const std::string& getScript() const;

    void setLanguage(int index);
    int  getLanguage() const;

    void runScript();
    void runScriptAsync();
    void cancelScript();
    bool isRunning() const;

    const std::string& getOutput() const;
    bool               hasExecutionError() const;

  private:
    void renderControls();
    void renderEditor();
    void renderOutput();

    std::string                        scriptText;
    std::string                        outputMessage;
    int                                selectedLanguage = 0;
    bool                               hasError         = false;
    bool                               running          = false;
    CADacomb::GUID                     activeTaskGuid;
    std::shared_ptr<std::atomic<bool>> alive;
};
