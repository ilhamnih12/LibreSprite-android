// Aseprite    | Copyright (C) 2001-2016  David Capello
// LibreSprite | Copyright (C) 2021       LibreSprite contributors
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/ui/main_window.h"

#include "app/app.h"
#include "app/app_menus.h"
#include "app/commands/commands.h"
#include "app/ini_file.h"
#include "app/modules/editors.h"
#include "app/pref/preferences.h"
#include "app/ui/color_bar.h"
#include "app/ui/touch_bar.h"
#include "app/ui/context_bar.h"
#include "app/ui/devconsole_view.h"
#include "app/ui/document_view.h"
#include "app/ui/editor/editor.h"
#include "app/ui/editor/editor_view.h"
#include "app/ui/home_view.h"
#include "app/ui/main_menu_bar.h"
#include "app/ui/mobile_bar.h"
#include "app/ui/notifications.h"
#include "app/ui/preview_editor.h"
#include "app/ui/skin/skin_property.h"
#include "app/ui/skin/skin_theme.h"
#include "app/ui/status_bar.h"
#include "app/ui/timeline.h"
#include "app/ui/toolbar.h"
#include "app/ui/workspace.h"
#include "app/ui/workspace_tabs.h"
#include "app/ui_context.h"
#include "base/path.h"
#include "ui/message.h"
#include "ui/splitter.h"
#include "ui/system.h"
#include "ui/view.h"

#include <algorithm>

namespace app {

using namespace ui;

MainWindow::MainWindow()
  : m_mode(NormalMode)
  , m_homeView(nullptr)
  , m_devConsoleView(nullptr)
{
  // Load all menus by first time.
  AppMenus::instance()->reload();

  bool altTouchBar = Preferences::instance().touchBar.alternatePosition();
  auto touchbarParent = altTouchBar ? touchBarAltPlaceholder() : touchBarPlaceholder();

  m_menuBar = new MainMenuBar();
  m_notifications = new Notifications();
  m_contextBar = new ContextBar();
  m_statusBar = new StatusBar();
  m_colorBar = new ColorBar(colorBarPlaceholder()->align());
  m_toolBar = new ToolBar();
  m_tabsBar = new WorkspaceTabs(this);
  m_workspace = new Workspace();
  m_previewEditor = new PreviewEditorWindow();
  m_timeline = new Timeline();
  m_touchBar = TouchBar::create(touchbarParent->align());
#if defined(ANDROID)
  m_mobileTopBar = new MobileTopBar(this);
  m_mobileBottomBar = new MobileBottomBar(this);
  m_mobileTopBar->setExpansive(true);
  m_mobileBottomBar->setExpansive(true);
#endif

  m_workspace->setTabsBar(m_tabsBar);
  m_workspace->ActiveViewChanged.connect(&MainWindow::onActiveViewChange, this);

  // configure all widgets to expansives
  m_menuBar->setExpansive(true);
  m_contextBar->setExpansive(true);
  m_contextBar->setVisible(false);
  m_statusBar->setExpansive(true);
  m_colorBar->setExpansive(true);
  m_touchBar->setExpansive(true);
  m_toolBar->setExpansive(true);
  m_tabsBar->setExpansive(true);
  m_timeline->setExpansive(true);
  m_workspace->setExpansive(true);
  m_notifications->setVisible(false);

  // Setup the menus
  m_menuBar->setMenu(AppMenus::instance()->getRootMenu());

  // Add the widgets in the boxes
#if defined(ANDROID)
  mobileTopBarPlaceholder()->addChild(m_mobileTopBar);
  mobileBottomBarPlaceholder()->addChild(m_mobileBottomBar);
#endif
  menuBarPlaceholder()->addChild(m_menuBar);
  menuBarPlaceholder()->addChild(m_notifications);
  contextBarPlaceholder()->addChild(m_contextBar);
  colorBarPlaceholder()->addChild(m_colorBar);

  touchbarParent->addChild(m_touchBar.get());

  bool leftToolbar = Preferences::instance().general.leftToolBar();
  if (!has_config_value("general", "left_tool_bar")) {
#if defined(ANDROID)
    leftToolbar = false;
#endif
    Preferences::instance().general.leftToolBar(leftToolbar);
  }
  auto toolbarParent = leftToolbar ? toolBarAltPlaceholder() : this->toolBarPlaceholder();
  toolbarParent->addChild(m_toolBar);

  statusBarPlaceholder()->addChild(m_statusBar);
  tabsPlaceholder()->addChild(m_tabsBar);
  workspacePlaceholder()->addChild(m_workspace);
  timelinePlaceholder()->addChild(m_timeline);

  // Default splitter positions
  int defaultColorW = m_colorBar->sizeHint().w;
#if defined(ANDROID)
  if (ui::display_w() > 0) {
    defaultColorW = std::min(defaultColorW, std::max(56 * ui::guiscale(), ui::display_w() * 25 / 100));
  }
  // On Android smartphones, start with Color & Layer drawers collapsed so the
  // canvas opens spacious and clean (1-tap toggleable from MobileBottomBar).
  if (get_config_int("android_mobile", "drawers_v2_init", 0) == 0) {
    Preferences::instance().general.visibleColorBar(false);
    Preferences::instance().general.visibleTimeline(false);
    set_config_int("android_mobile", "drawers_v2_init", 1);
  }
#endif
  colorBarSplitter()->setPosition(defaultColorW);
  timelineSplitter()->setPosition(64);

  bool verticalTimeline = Preferences::instance().general.verticalTimeline();
  if (!has_config_value("general", "vertical_timeline")) {
#if defined(ANDROID)
    // Only use vertical timeline when screen is landscape and wide enough;
    // in Portrait smartphones, horizontal bottom timeline preserves canvas width!
    verticalTimeline = (ui::display_w() > ui::display_h() && ui::display_w() >= 520 * ui::guiscale());
#endif
    Preferences::instance().general.verticalTimeline(verticalTimeline);
  }
  timelineSplitter()->setAlign(verticalTimeline ? HORIZONTAL : VERTICAL);

  bool touchBarVisible = Preferences::instance().touchBar.visible();
  if (!has_config_value("touch_bar", "visible")) {
#if defined(ANDROID)
    touchBarVisible = true;
#endif
    Preferences::instance().touchBar.visible(touchBarVisible);
  }

  applyResponsiveMobileLayout();

  // Prepare the window
  remapWindow();

  AppMenus::instance()->rebuildRecentList();
}

void MainWindow::alternateTimeline() {
  auto old = Preferences::instance().general.verticalTimeline();
  Preferences::instance().general.verticalTimeline(!old);
  timelineSplitter()->setAlign(Preferences::instance().general.verticalTimeline() ? HORIZONTAL : VERTICAL);
  configureWorkspaceLayout();
}

void MainWindow::alternateToolbar() {
  auto left = !Preferences::instance().general.leftToolBar();
  Preferences::instance().general.leftToolBar(left);
#if defined(ANDROID)
  applyResponsiveMobileLayout();
  configureWorkspaceLayout();
#else
  auto parent = left ? toolBarAltPlaceholder() : toolBarPlaceholder();
  m_toolBar->parent()->removeChild(m_toolBar);
  parent->addChild(m_toolBar);
  remapWindow();
#endif
}

void MainWindow::alternateTouchbar() {
  auto alt = !Preferences::instance().touchBar.alternatePosition();
  Preferences::instance().touchBar.alternatePosition(alt);
  m_responsiveInitialized = false;
  applyResponsiveMobileLayout();
  configureWorkspaceLayout();
}

void MainWindow::toggleTouchbar() {
  auto visible = !Preferences::instance().touchBar.visible();
  Preferences::instance().touchBar.visible(visible);
  configureWorkspaceLayout();
}

void MainWindow::toggleColorBar() {
  bool vis = !Preferences::instance().general.visibleColorBar();
  Preferences::instance().general.visibleColorBar(vis);
#if defined(ANDROID)
  if (vis && ui::display_h() > ui::display_w()) {
    Preferences::instance().general.visibleTimeline(false);
  }
#endif
  configureWorkspaceLayout();
}

void MainWindow::toggleToolBar() {
  bool vis = !Preferences::instance().general.visibleToolBar();
  Preferences::instance().general.visibleToolBar(vis);
  configureWorkspaceLayout();
}

void MainWindow::toggleMobileFocusMode() {
  m_mobileFocusMode = !m_mobileFocusMode;
  configureWorkspaceLayout();
}

void MainWindow::toggleMobileMenuBar() {
  m_mobileMenuVisible = !m_mobileMenuVisible;
  configureWorkspaceLayout();
}

void MainWindow::toggleMobileContextBar() {
  if (m_contextBar)
    m_mobileContextVisible = !m_contextBar->isVisible();
  else
    m_mobileContextVisible = !m_mobileContextVisible;
  configureWorkspaceLayout();
}

void MainWindow::toggleMobileColorDrawer() {
  toggleColorBar();
}

void MainWindow::toggleMobileTimelineDrawer() {
  bool vis = !getTimelineVisibility();
#if defined(ANDROID)
  if (vis && ui::display_h() > ui::display_w()) {
    Preferences::instance().general.visibleColorBar(false);
  }
#endif
  setTimelineVisibility(vis);
}

bool MainWindow::isColorBarVisible() const {
  return Preferences::instance().general.visibleColorBar();
}

bool MainWindow::isToolBarVisible() const {
  return Preferences::instance().general.visibleToolBar();
}

void MainWindow::onDisplayResize() {
  applyResponsiveMobileLayout();
  configureWorkspaceLayout();
}

void MainWindow::applyResponsiveMobileLayout() {
#if defined(ANDROID)
  int dispW = ui::display_w();
  int dispH = ui::display_h();
  if (dispW <= 0 || dispH <= 0)
    return;

  bool isPortrait = (dispH > dispW);
  bool altTouchBar = Preferences::instance().touchBar.alternatePosition();

  // 1) Custom user TouchBar placement
  ui::Widget* desiredTouchParent = nullptr;
  int desiredTouchAlign = ui::VERTICAL;
  if (isPortrait || dispW < 460 * ui::guiscale()) {
    desiredTouchParent = altTouchBar ? touchBarTopPlaceholder() : touchBarBottomPlaceholder();
    desiredTouchAlign = ui::HORIZONTAL;
  }
  else {
    desiredTouchParent = altTouchBar ? touchBarAltPlaceholder() : touchBarPlaceholder();
    desiredTouchAlign = ui::VERTICAL;
  }

  if (m_touchBar && m_touchBar->parent() != desiredTouchParent) {
    if (m_touchBar->parent())
      m_touchBar->parent()->removeChild(m_touchBar.get());
    m_touchBar->updateOrientation(desiredTouchAlign);
    desiredTouchParent->addChild(m_touchBar.get());
  }
  else if (m_touchBar) {
    m_touchBar->updateOrientation(desiredTouchAlign);
    m_touchBar->organize();
  }

  // 2) Responsive ToolBar Dock:
  //    Portrait -> Full-width 6x2 Bottom Grid (100% edge-to-edge canvas!)
  //    Landscape -> Side 2x6 Grid (preserves vertical canvas height!)
  if (m_toolBar) {
    m_toolBar->setHorizontalMode(isPortrait);
    bool leftPref = Preferences::instance().general.leftToolBar();
    ui::Widget* desiredToolParent = isPortrait
      ? static_cast<ui::Widget*>(mobileToolBarBottomPlaceholder())
      : static_cast<ui::Widget*>(leftPref ? toolBarAltPlaceholder() : toolBarPlaceholder());
    if (m_toolBar->parent() != desiredToolParent) {
      if (m_toolBar->parent())
        m_toolBar->parent()->removeChild(m_toolBar);
      desiredToolParent->addChild(m_toolBar);
    }
  }

  // 3) Responsive ColorBar Drawer:
  //    Portrait -> Full-width Bottom Drawer (side-by-side Palette | Wheel)
  //    Landscape -> Left Side Drawer
  if (m_colorBar) {
    m_colorBar->setBottomDrawerMode(isPortrait);
    ui::Widget* desiredColorParent = isPortrait
      ? static_cast<ui::Widget*>(mobileColorDrawerPlaceholder())
      : static_cast<ui::Widget*>(colorBarPlaceholder());
    if (m_colorBar->parent() != desiredColorParent) {
      if (m_colorBar->parent())
        m_colorBar->parent()->removeChild(m_colorBar);
      desiredColorParent->addChild(m_colorBar);
    }

    if (isPortrait) {
      int drawerH = MID(118 * ui::guiscale(), dispH * 38 / 100, 185 * ui::guiscale());
      mobileColorDrawerPlaceholder()->setMinSize(gfx::Size(0, drawerH));
      mobileColorDrawerPlaceholder()->setMaxSize(gfx::Size(dispW, drawerH));
    }
  }

  // 4) Timeline splitter & Landscape ColorBar width clamping
  if (!m_responsiveInitialized || isPortrait != m_lastPortraitState) {
    m_responsiveInitialized = true;
    m_lastPortraitState = isPortrait;

    if (isPortrait) {
      // Ensure Color Drawer and Timeline Drawer aren't stacked simultaneously in Portrait
      if (Preferences::instance().general.visibleColorBar() &&
          Preferences::instance().general.visibleTimeline()) {
        Preferences::instance().general.visibleTimeline(false);
      }
      timelineSplitter()->setAlign(ui::VERTICAL);
      timelineSplitter()->setPosition(62);
    }
    else {
      bool vertPref = Preferences::instance().general.verticalTimeline();
      timelineSplitter()->setAlign(vertPref ? ui::HORIZONTAL : ui::VERTICAL);
      timelineSplitter()->setPosition(64);
    }

    double sideColorW = std::max<double>(76 * ui::guiscale(), dispW * 0.27);
    colorBarSplitter()->setPosition(sideColorW);
  }
#endif
}

MainWindow::~MainWindow()
{
  if (m_devConsoleView) {
    if (m_devConsoleView->parent())
      m_workspace->removeView(m_devConsoleView);
    delete m_devConsoleView;
  }
  if (m_homeView) {
    if (m_homeView->parent())
      m_workspace->removeView(m_homeView);
    delete m_homeView;
  }
  delete m_mobileTopBar;
  delete m_mobileBottomBar;
  delete m_contextBar;
  delete m_previewEditor;

  // Destroy the workspace first so ~Editor can dettach slots from
  // ColorBar. TODO this is a terrible hack for slot/signal stuff,
  // connections should be handle in a better/safer way.
  delete m_workspace;

  // Remove the root-menu from the menu-bar (because the rootmenu
  // module should destroy it).
  m_menuBar->setMenu(NULL);
}

DocumentView* MainWindow::getDocView()
{
  return dynamic_cast<DocumentView*>(m_workspace->activeView());
}

HomeView* MainWindow::getHomeView()
{
  if (!m_homeView)
    m_homeView = new HomeView;
  return m_homeView;
}

void MainWindow::reloadMenus()
{
  m_menuBar->reload();

  layout();
  invalidate();
}

void MainWindow::showNotification(INotificationDelegate* del)
{
  m_notifications->addLink(del);
  m_notifications->setVisible(true);
  m_notifications->parent()->layout();
}

void MainWindow::showHomeOnOpen()
{
  if (!getHomeView()->parent()) {
    TabView* selectedTab = m_tabsBar->getSelectedTab();

    // Show "Home" tab in the first position, and select it only if
    // there is no other view selected.
    m_workspace->addView(m_homeView, 0);
    if (selectedTab)
      m_tabsBar->selectTab(selectedTab);
    else
      m_tabsBar->selectTab(m_homeView);
  }
}

void MainWindow::showHome()
{
  if (!getHomeView()->parent()) {
    m_workspace->addView(m_homeView, 0);
  }
  m_tabsBar->selectTab(m_homeView);
}

bool MainWindow::isHomeSelected()
{
  return (m_tabsBar->getSelectedTab() == m_homeView && m_homeView);
}

void MainWindow::showDevConsole()
{
  if (!m_devConsoleView)
    m_devConsoleView = new DevConsoleView;

  if (!m_devConsoleView->parent()) {
    m_workspace->addView(m_devConsoleView);
    m_tabsBar->selectTab(m_devConsoleView);
  }
}

void MainWindow::setMode(Mode mode)
{
  // Check if we already are in the given mode.
  if (m_mode == mode)
    return;

  m_mode = mode;
  configureWorkspaceLayout();
}

bool MainWindow::getTimelineVisibility() const
{
  return Preferences::instance().general.visibleTimeline();
}

void MainWindow::setTimelineVisibility(bool visible)
{
  Preferences::instance().general.visibleTimeline(visible);

  configureWorkspaceLayout();
}

void MainWindow::popTimeline()
{
  Preferences& preferences = Preferences::instance();

  if (!preferences.general.autoshowTimeline())
    return;

  if (!getTimelineVisibility())
    setTimelineVisibility(true);
}

void MainWindow::showDataRecovery(crash::DataRecovery* dataRecovery)
{
  getHomeView()->showDataRecovery(dataRecovery);
}

bool MainWindow::onProcessMessage(ui::Message* msg)
{
  if (msg->type() == kOpenMessage) {
    showHomeOnOpen();
#if defined(ANDROID)
    m_responsiveInitialized = false;
    applyResponsiveMobileLayout();
    configureWorkspaceLayout();
#endif
  }

  return Window::onProcessMessage(msg);
}

void MainWindow::onSaveLayout(SaveLayoutEvent& ev)
{
  Window::onSaveLayout(ev);
}

// When the active view is changed from methods like
// Workspace::splitView(), this function is called, and we have to
// inform to the UIContext that the current view has changed.
void MainWindow::onActiveViewChange()
{
  if (DocumentView* docView = getDocView())
    UIContext::instance()->setActiveView(docView);
  else
    UIContext::instance()->setActiveView(nullptr);

  configureWorkspaceLayout();
}

bool MainWindow::isTabModified(Tabs* tabs, TabView* tabView)
{
  if (DocumentView* docView = dynamic_cast<DocumentView*>(tabView)) {
    Document* document = docView->document();
    return document->isModified();
  }
  else {
    return false;
  }
}

bool MainWindow::canCloneTab(Tabs* tabs, TabView* tabView)
{
  ASSERT(tabView)

  WorkspaceView* view = dynamic_cast<WorkspaceView*>(tabView);
  return view->canCloneWorkspaceView();
}

void MainWindow::onSelectTab(Tabs* tabs, TabView* tabView)
{
  if (!tabView)
    return;

  WorkspaceView* view = dynamic_cast<WorkspaceView*>(tabView);
  if (m_workspace->activeView() != view)
    m_workspace->setActiveView(view);
}

void MainWindow::onCloseTab(Tabs* tabs, TabView* tabView)
{
  WorkspaceView* view = dynamic_cast<WorkspaceView*>(tabView);
  ASSERT(view);
  if (view)
    m_workspace->closeView(view, false);
}

void MainWindow::onCloneTab(Tabs* tabs, TabView* tabView, int pos)
{
  EditorView::SetScrollUpdateMethod(EditorView::KeepOrigin);

  WorkspaceView* view = dynamic_cast<WorkspaceView*>(tabView);
  WorkspaceView* clone = view->cloneWorkspaceView();
  ASSERT(clone);

  m_workspace->addViewToPanel(
    static_cast<WorkspaceTabs*>(tabs)->panel(), clone, true, pos);

  clone->onClonedFrom(view);
}

void MainWindow::onContextMenuTab(Tabs* tabs, TabView* tabView)
{
  WorkspaceView* view = dynamic_cast<WorkspaceView*>(tabView);
  ASSERT(view);
  if (view)
    view->onTabPopup(m_workspace);
}

void MainWindow::onMouseOverTab(Tabs* tabs, TabView* tabView)
{
  // Note: tabView can be NULL
  if (DocumentView* docView = dynamic_cast<DocumentView*>(tabView)) {
    Document* document = docView->document();

    std::string name;
    if (Preferences::instance().general.showFullPath())
      name = document->filename();
    else
      name = base::get_file_name(document->filename());

    m_statusBar->setStatusText(250, "%s", name.c_str());
  }
  else {
    m_statusBar->clearText();
  }
}

DropViewPreviewResult MainWindow::onFloatingTab(Tabs* tabs, TabView* tabView, const gfx::Point& pos)
{
  return m_workspace->setDropViewPreview(pos,
    dynamic_cast<WorkspaceView*>(tabView),
    static_cast<WorkspaceTabs*>(tabs));
}

void MainWindow::onDockingTab(Tabs* tabs, TabView* tabView)
{
  m_workspace->removeDropViewPreview();
}

DropTabResult MainWindow::onDropTab(Tabs* tabs, TabView* tabView, const gfx::Point& pos, bool clone)
{
  m_workspace->removeDropViewPreview();

  DropViewAtResult result =
    m_workspace->dropViewAt(pos, dynamic_cast<WorkspaceView*>(tabView), clone);

  if (result == DropViewAtResult::MOVED_TO_OTHER_PANEL)
    return DropTabResult::REMOVE;
  else if (result == DropViewAtResult::CLONED_VIEW)
    return DropTabResult::DONT_REMOVE;
  else
    return DropTabResult::NOT_HANDLED;
}

void MainWindow::configureWorkspaceLayout()
{
  bool normal = (m_mode == NormalMode);
  bool isDoc = (getDocView() != nullptr);
  bool focus = (m_mobileFocusMode && isDoc);

#if defined(ANDROID)
  bool isPortrait = (ui::display_h() > ui::display_w());

  if (m_mobileTopBar) {
    mobileTopBarPlaceholder()->setVisible(normal || focus);
    m_mobileTopBar->setVisible(normal || focus);
  }
  if (m_mobileBottomBar) {
    bool showBottomStrip = normal && isDoc && !focus;
    mobileBottomBarPlaceholder()->setVisible(showBottomStrip);
    m_mobileBottomBar->setVisible(showBottomStrip);
  }

  // MenuBar is toggled via [Menu] button on MobileTopBar (4x2 Portrait grid / 8x1 Landscape)
  m_menuBar->setVisible(normal && !focus && m_mobileMenuVisible);
  menuBarPlaceholder()->setVisible(m_menuBar->isVisible() || m_notifications->isVisible());

  // Tabs are managed cleanly via [Tab(N)] popup switcher on MobileTopBar to save vertical space
  m_tabsBar->setVisible(false);
  tabsPlaceholder()->setVisible(false);

  bool wantColor = normal && (isDoc || !isPortrait) && isDoc &&
                   Preferences::instance().general.visibleColorBar();
  // Allow peeking Color drawer even in Zen Focus mode if user tapped [Warna]
  if (focus && Preferences::instance().general.visibleColorBar())
    wantColor = true;

  colorBarPlaceholder()->setVisible(wantColor && m_colorBar->parent() == colorBarPlaceholder());
  mobileColorDrawerPlaceholder()->setVisible(wantColor && m_colorBar->parent() == mobileColorDrawerPlaceholder());
  m_colorBar->setVisible(wantColor);

  bool showTouchBar =
    isDoc && Preferences::instance().touchBar.visible() &&
    (normal || focus);
  m_touchBar->setVisible(showTouchBar);
  touchBarTopPlaceholder()->setVisible(showTouchBar && m_touchBar->parent() == touchBarTopPlaceholder());
  touchBarBottomPlaceholder()->setVisible(showTouchBar && m_touchBar->parent() == touchBarBottomPlaceholder());
  touchBarPlaceholder()->setVisible(showTouchBar && m_touchBar->parent() == touchBarPlaceholder());
  touchBarAltPlaceholder()->setVisible(showTouchBar && m_touchBar->parent() == touchBarAltPlaceholder());

  bool showTools = normal && isDoc && !focus && Preferences::instance().general.visibleToolBar();
  m_toolBar->setVisible(showTools);
  mobileToolBarBottomPlaceholder()->setVisible(showTools && m_toolBar->parent() == mobileToolBarBottomPlaceholder());
  toolBarPlaceholder()->setVisible(showTools && m_toolBar->parent() == toolBarPlaceholder());
  toolBarAltPlaceholder()->setVisible(showTools && m_toolBar->parent() == toolBarAltPlaceholder());

  m_statusBar->setVisible(false);
  statusBarPlaceholder()->setVisible(false);

  bool showCtx = isDoc && !focus && m_mobileContextVisible &&
    (m_mode == NormalMode || m_mode == ContextBarAndTimelineMode);
  m_contextBar->setVisible(showCtx);
  contextBarPlaceholder()->setVisible(showCtx);

  timelinePlaceholder()->setVisible(
    isDoc && !focus &&
    (m_mode == NormalMode ||
     m_mode == ContextBarAndTimelineMode) &&
    Preferences::instance().general.visibleTimeline());

  if (m_contextBar->isVisible()) {
    m_contextBar->updateForActiveTool();
  }
  if (m_mobileTopBar)
    m_mobileTopBar->refreshState();
  if (m_mobileBottomBar)
    m_mobileBottomBar->refreshState();
#else
  m_menuBar->setVisible(normal && !focus);
  m_tabsBar->setVisible(normal && !focus);
  colorBarPlaceholder()->setVisible(
    normal && isDoc && !focus && Preferences::instance().general.visibleColorBar());

  bool showTouchBar =
    isDoc && Preferences::instance().touchBar.visible() &&
    (normal || focus);
  m_touchBar->setVisible(showTouchBar);
  touchBarTopPlaceholder()->setVisible(showTouchBar && m_touchBar->parent() == touchBarTopPlaceholder());
  touchBarBottomPlaceholder()->setVisible(showTouchBar && m_touchBar->parent() == touchBarBottomPlaceholder());
  touchBarPlaceholder()->setVisible(showTouchBar && m_touchBar->parent() == touchBarPlaceholder());
  touchBarAltPlaceholder()->setVisible(showTouchBar && m_touchBar->parent() == touchBarAltPlaceholder());

  m_toolBar->setVisible(
    normal && isDoc && !focus && Preferences::instance().general.visibleToolBar());
  m_statusBar->setVisible(normal && !focus);
  m_contextBar->setVisible(
    isDoc && !focus &&
    (m_mode == NormalMode ||
     m_mode == ContextBarAndTimelineMode));
  timelinePlaceholder()->setVisible(
    isDoc && !focus &&
    (m_mode == NormalMode ||
     m_mode == ContextBarAndTimelineMode) &&
    Preferences::instance().general.visibleTimeline());

  if (m_contextBar->isVisible()) {
    m_contextBar->updateForActiveTool();
  }
#endif

  layout();
  invalidate();
}

} // namespace app
