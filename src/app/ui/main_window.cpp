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
  menuBarPlaceholder()->addChild(m_menuBar);
  menuBarPlaceholder()->addChild(m_notifications);
  contextBarPlaceholder()->addChild(m_contextBar);
  colorBarPlaceholder()->addChild(m_colorBar);

  touchbarParent->addChild(m_touchBar.get());

  bool leftToolbar = Preferences::instance().general.leftToolBar();
  if (!has_config_value("general", "left_tool_bar")) {
#if defined(ANDROID)
    // On smartphones keep ToolBar on the right side so ColorBar (left) and
    // ToolBar (right) frame the canvas cleanly without stacking two columns left.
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
    // Keep ColorBar compact on narrow smartphone screens (~20-24% max width)
    defaultColorW = std::min(defaultColorW, std::max(44 * ui::guiscale(), ui::display_w() * 22 / 100));
  }
#endif
  colorBarSplitter()->setPosition(defaultColorW);
  timelineSplitter()->setPosition(74);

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
  auto parent = left ? toolBarAltPlaceholder() : toolBarPlaceholder();
  m_toolBar->parent()->removeChild(m_toolBar);
  parent->addChild(m_toolBar);
  remapWindow();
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

  // In Portrait (or narrow compact width), dock TouchBar horizontally at bottom
  // (or top when alternatePosition is enabled) so it becomes a thumb-friendly
  // mobile action bar instead of eating precious horizontal canvas width!
  ui::Widget* desiredParent = nullptr;
  int desiredAlign = ui::VERTICAL;
  if (isPortrait || dispW < 460 * ui::guiscale()) {
    desiredParent = altTouchBar ? touchBarTopPlaceholder() : touchBarBottomPlaceholder();
    desiredAlign = ui::HORIZONTAL;
  }
  else {
    desiredParent = altTouchBar ? touchBarAltPlaceholder() : touchBarPlaceholder();
    desiredAlign = ui::VERTICAL;
  }

  if (m_touchBar && m_touchBar->parent() != desiredParent) {
    if (m_touchBar->parent())
      m_touchBar->parent()->removeChild(m_touchBar.get());
    m_touchBar->updateOrientation(desiredAlign);
    desiredParent->addChild(m_touchBar.get());
  }
  else if (m_touchBar) {
    m_touchBar->updateOrientation(desiredAlign);
    m_touchBar->organize();
  }

  // Auto-adapt Timeline orientation on Portrait vs Landscape transitions:
  // Portrait always uses bottom horizontal timeline so sprite canvas isn't crushed.
  if (!m_responsiveInitialized || isPortrait != m_lastPortraitState) {
    m_responsiveInitialized = true;
    m_lastPortraitState = isPortrait;

    if (isPortrait) {
      timelineSplitter()->setAlign(ui::VERTICAL);
      timelineSplitter()->setPosition(74);
    }
    else {
      bool vertPref = Preferences::instance().general.verticalTimeline();
      timelineSplitter()->setAlign(vertPref ? ui::HORIZONTAL : ui::VERTICAL);
      timelineSplitter()->setPosition(74);
    }

    // Clamp ColorBar splitter width so it never swallows more than 28% of screen width
    double maxColorW = std::max<double>(42 * ui::guiscale(), dispW * 0.25);
    if (colorBarSplitter()->getPosition() > maxColorW) {
      colorBarSplitter()->setPosition(maxColorW);
    }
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
  if (msg->type() == kOpenMessage)
    showHomeOnOpen();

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

  m_menuBar->setVisible(normal && !focus);
  m_tabsBar->setVisible(normal && !focus);
  colorBarPlaceholder()->setVisible(
    normal && isDoc && !focus && Preferences::instance().general.visibleColorBar());

  // TouchBar stays accessible even in mobile focus/zen mode so user can tap
  // FULL / UNDO / REDO / PAL / TOOL to restore panels anytime on touchscreen!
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

  layout();
  invalidate();
}

} // namespace app
