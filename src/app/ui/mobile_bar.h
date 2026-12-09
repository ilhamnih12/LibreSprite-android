// LibreSprite Android Mobile Edition
// Native Android Top App Bar & Bottom Quick-Action Strip

#pragma once

#include "app/tools/active_tool_observer.h"
#include "base/connection.h"
#include "ui/box.h"

namespace app {

  class MainWindow;
  class MobileActionButton;

  class MobileTopBar : public ui::Box
                     , public tools::ActiveToolObserver {
  public:
    explicit MobileTopBar(MainWindow* mainWindow);
    ~MobileTopBar() override;

    void refreshState();

    // ActiveToolObserver
    void onActiveToolChange(tools::Tool* tool) override;
    void onSelectedToolChange(tools::Tool* tool) override;

  protected:
    void onSizeHint(ui::SizeHintEvent& ev) override;
    void onResize(ui::ResizeEvent& ev) override;

  private:
    void updateBrushLabel();
    void openTabSwitcherPopup();
    void openBrushSizePopup();
    void stepBrushSize(int delta);
    void connectToolBrushSignal(tools::Tool* tool);

    MainWindow* m_mainWindow;

    // Shared buttons
    MobileActionButton* m_menuBtn = nullptr;
    MobileActionButton* m_tabBtn = nullptr;

    // Home-mode buttons
    MobileActionButton* m_newBtn = nullptr;
    MobileActionButton* m_openBtn = nullptr;
    MobileActionButton* m_prefsBtn = nullptr;

    // Editor-mode buttons
    MobileActionButton* m_undoBtn = nullptr;
    MobileActionButton* m_redoBtn = nullptr;
    MobileActionButton* m_brushDecBtn = nullptr;
    MobileActionButton* m_brushValBtn = nullptr;
    MobileActionButton* m_brushIncBtn = nullptr;
    MobileActionButton* m_optionsBtn = nullptr;
    MobileActionButton* m_fullBtn = nullptr;
    MobileActionButton* m_focusColorBtn = nullptr;

    base::ScopedConnection m_brushSizeConn;
    base::ScopedConnection m_fgColorConn;
    base::ScopedConnection m_bgColorConn;
  };

  class MobileBottomBar : public ui::Box {
  public:
    explicit MobileBottomBar(MainWindow* mainWindow);
    ~MobileBottomBar() override;

    void refreshState();

  protected:
    void onSizeHint(ui::SizeHintEvent& ev) override;
    void onResize(ui::ResizeEvent& ev) override;

  private:
    MainWindow* m_mainWindow;
    MobileActionButton* m_colorBtn = nullptr;
    MobileActionButton* m_swapBtn = nullptr;
    MobileActionButton* m_layerBtn = nullptr;
    MobileActionButton* m_addLayerBtn = nullptr;
    MobileActionButton* m_addFrameBtn = nullptr;
    MobileActionButton* m_playBtn = nullptr;
    MobileActionButton* m_fitBtn = nullptr;

    base::ScopedConnection m_fgColorConn;
    base::ScopedConnection m_bgColorConn;
  };

} // namespace app
