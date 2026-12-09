// LibreSprite | Copyright (C) 2026 LibreSprite contributors
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/app.h"
#include "app/commands/command.h"
#include "app/commands/params.h"
#include "app/ui/main_window.h"

namespace app {

  class ToggleColorbarCommand : public Command {
  public:
    Command* clone() const override { return new ToggleColorbarCommand(*this); }

    ToggleColorbarCommand()
      : Command{"ToggleColorbar", "Toggle Color Bar", CmdUIOnlyFlag}
    {}

  protected:
    bool onEnabled(Context*) override { return true; }
    bool onChecked(Context*) override {
      return App::instance()->mainWindow()->isColorBarVisible();
    }
    void onExecute(Context*) override {
      App::instance()->mainWindow()->toggleColorBar();
    }
  };

  class ToggleToolbarCommand : public Command {
  public:
    Command* clone() const override { return new ToggleToolbarCommand(*this); }

    ToggleToolbarCommand()
      : Command{"ToggleToolbar", "Toggle Toolbar", CmdUIOnlyFlag}
    {}

  protected:
    bool onEnabled(Context*) override { return true; }
    bool onChecked(Context*) override {
      return App::instance()->mainWindow()->isToolBarVisible();
    }
    void onExecute(Context*) override {
      App::instance()->mainWindow()->toggleToolBar();
    }
  };

  class MobileFocusModeCommand : public Command {
  public:
    Command* clone() const override { return new MobileFocusModeCommand(*this); }

    MobileFocusModeCommand()
      : Command{"MobileFocusMode", "Focus Canvas Mode", CmdUIOnlyFlag}
    {}

  protected:
    bool onEnabled(Context*) override { return true; }
    bool onChecked(Context*) override {
      return App::instance()->mainWindow()->isMobileFocusMode();
    }
    void onExecute(Context*) override {
      App::instance()->mainWindow()->toggleMobileFocusMode();
    }
  };

  Command* CommandFactory::createToggleColorbarCommand()
  {
    return new ToggleColorbarCommand;
  }

  Command* CommandFactory::createToggleToolbarCommand()
  {
    return new ToggleToolbarCommand;
  }

  Command* CommandFactory::createMobileFocusModeCommand()
  {
    return new MobileFocusModeCommand;
  }

} // namespace app
