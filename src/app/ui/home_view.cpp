// Aseprite    | Copyright (C) 2001-2016  David Capello
// LibreSprite | Copyright (C) 2021       LibreSprite contributors
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License version 2 as
// published by the Free Software Foundation.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/ui/home_view.h"

#include "app/app.h"
#include "app/app_menus.h"
#include "app/commands/commands.h"
#include "app/commands/params.h"
#include "app/ui/data_recovery_view.h"
#include "app/ui/main_window.h"
#include "app/ui/recent_listbox.h"
#include "app/ui/skin/skin_style_property.h"
#include "app/ui/skin/skin_theme.h"
#include "app/ui/workspace.h"
#include "app/ui/workspace_tabs.h"
#include "app/ui_context.h"
#include "base/bind.h"
#include "base/exception.h"
#include "ui/button.h"
#include "ui/label.h"
#include "ui/resize_event.h"
#include "ui/splitter.h"
#include "ui/system.h"
#include "ui/textbox.h"
#include "ui/view.h"

namespace app {

using namespace ui;
using namespace app::skin;

HomeView::HomeView()
  : m_files(new RecentFilesListBox)
  , m_folders(new RecentFoldersListBox)
  , m_dataRecovery(nullptr)
  , m_dataRecoveryView(nullptr)
{
  SkinTheme* theme = static_cast<SkinTheme*>(this->theme());
  setBgColor(theme->colors.workspace());
  setChildSpacing(8 * guiscale());

  newFile()->Click.connect(base::Bind(&HomeView::onNewFile, this));
  openFile()->Click.connect(base::Bind(&HomeView::onOpenFile, this));
  recoverSprites()->Click.connect(base::Bind(&HomeView::onRecoverSprites, this));

#if defined(ANDROID)
  headerPlaceholder()->setVisible(false);

  m_mobileHeroBox = new VBox();
  m_mobileHeroBox->setBorder(gfx::Border(6 * guiscale(), 6 * guiscale(), 6 * guiscale(), 2 * guiscale()));
  m_mobileHeroBox->setChildSpacing(6 * guiscale());

  HBox* primaryRow = new HBox();
  primaryRow->setChildSpacing(6 * guiscale());

  m_mobileNewBtn = new Button("+ Buat Kanvas Baru");
  m_mobileNewBtn->setExpansive(true);
  m_mobileNewBtn->setMinSize(gfx::Size(80 * guiscale(), 28 * guiscale()));
  m_mobileNewBtn->Click.connect(base::Bind(&HomeView::onNewFile, this));

  m_mobileOpenBtn = new Button("Buka File Sprite...");
  m_mobileOpenBtn->setExpansive(true);
  m_mobileOpenBtn->setMinSize(gfx::Size(80 * guiscale(), 28 * guiscale()));
  m_mobileOpenBtn->Click.connect(base::Bind(&HomeView::onOpenFile, this));

  primaryRow->addChild(m_mobileNewBtn);
  primaryRow->addChild(m_mobileOpenBtn);
  m_mobileHeroBox->addChild(primaryRow);

  m_mobileRecoverBtn = new Button("Pulihkan Sprite (Data Recovery)...");
  m_mobileRecoverBtn->setMinSize(gfx::Size(80 * guiscale(), 24 * guiscale()));
  m_mobileRecoverBtn->setVisible(false);
  m_mobileRecoverBtn->Click.connect(base::Bind(&HomeView::onRecoverSprites, this));
  m_mobileHeroBox->addChild(m_mobileRecoverBtn);

  insertChild(0, m_mobileHeroBox);
#endif

  filesView()->attachToView(m_files);
  foldersView()->attachToView(m_folders);

  recoverSpritesPlaceholder()->setVisible(false);
}

HomeView::~HomeView()
{
  if (m_dataRecoveryView) {
    if (m_dataRecoveryView->parent())
      App::instance()->workspace()->removeView(m_dataRecoveryView);
    delete m_dataRecoveryView;
  }
}

void HomeView::showDataRecovery(crash::DataRecovery* dataRecovery)
{
  m_dataRecovery = dataRecovery;
#if defined(ANDROID)
  if (m_mobileRecoverBtn)
    m_mobileRecoverBtn->setVisible(true);
#else
  recoverSpritesPlaceholder()->setVisible(true);
#endif
}

std::string HomeView::getTabText()
{
  return "Home";
}

TabIcon HomeView::getTabIcon()
{
  return TabIcon::HOME;
}

bool HomeView::onCloseView(Workspace* workspace, bool quitting)
{
  workspace->removeView(this);
  return true;
}

void HomeView::onTabPopup(Workspace* workspace)
{
  Menu* menu = AppMenus::instance()->getTabPopupMenu();
  if (!menu)
    return;

  menu->showPopup(ui::get_mouse_position());
}

void HomeView::onWorkspaceViewSelected()
{
}

void HomeView::onNewFile()
{
  Command* command = CommandsModule::instance()->getCommandByName(CommandId::NewFile);
  UIContext::instance()->executeCommand(command);
}

void HomeView::onOpenFile()
{
  Command* command = CommandsModule::instance()->getCommandByName(CommandId::OpenFile);
  UIContext::instance()->executeCommand(command);
}

void HomeView::onResize(ui::ResizeEvent& ev)
{
  int w = ev.bounds().w;
  int h = ev.bounds().h;
  int scale = ui::guiscale();

#if defined(ANDROID)
  headerPlaceholder()->setVisible(false);
  foldersPlaceholder()->setVisible(h > 150 * scale);
  recentSplitter()->setAlign((h > w || w < 420 * scale) ? ui::VERTICAL : ui::HORIZONTAL);
#else
  headerPlaceholder()->setVisible(h > 200 * scale);
  splash()->setVisible(w >= 420 * scale);
  foldersPlaceholder()->setVisible(h > 150 * scale);
  recentSplitter()->setAlign((h > w && w < 380 * scale) ? ui::VERTICAL : ui::HORIZONTAL);
#endif

  ui::Box::onResize(ev);
}

void HomeView::onRecoverSprites()
{
  if (!m_dataRecoveryView) {
    m_dataRecoveryView = new DataRecoveryView(m_dataRecovery);

    // Hide the "Recover Lost Sprites" button when the
    // DataRecoveryView is empty.
    m_dataRecoveryView->Empty.connect(
      [this]{
        recoverSpritesPlaceholder()->setVisible(false);
#if defined(ANDROID)
        if (m_mobileRecoverBtn)
          m_mobileRecoverBtn->setVisible(false);
#endif
        layout();
      });
  }

  if (!m_dataRecoveryView->parent())
    App::instance()->workspace()->addView(m_dataRecoveryView);

  App::instance()->mainWindow()->getTabsBar()->selectTab(m_dataRecoveryView);
}

} // namespace app
