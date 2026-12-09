// LibreSprite Android Mobile Edition
// Native Android Top App Bar & Bottom Quick-Action Strip

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "app/ui/mobile_bar.h"

#include "app/app.h"
#include "app/color_utils.h"
#include "app/commands/command.h"
#include "app/commands/commands.h"
#include "app/commands/params.h"
#include "app/pref/preferences.h"
#include "app/tools/active_tool.h"
#include "app/tools/tool.h"
#include "app/ui/context_bar.h"
#include "app/ui/document_view.h"
#include "app/ui/main_menu_bar.h"
#include "app/ui/main_window.h"
#include "app/ui/skin/skin_theme.h"
#include "app/ui/tabs.h"
#include "app/ui/workspace.h"
#include "app/ui/workspace_tabs.h"
#include "app/ui_context.h"
#include "base/bind.h"
#include "base/convert_to.h"
#include "doc/brush.h"
#include "she/font.h"
#include "ui/button.h"
#include "ui/graphics.h"
#include "ui/menu.h"
#include "ui/paint_event.h"
#include "ui/resize_event.h"
#include "ui/size_hint_event.h"
#include "ui/system.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace app {

using namespace app::skin;
using namespace gfx;
using namespace ui;

namespace {

enum class MobileIcon {
  None,
  MenuBars,
  UndoArrow,
  RedoArrow,
  ColorSwatch,
  SwapColors,
  LayersStack,
  FullscreenCorners
};

static void execNamedCommand(const char* name, const Params& params = Params())
{
  if (Command* cmd = CommandsModule::instance()->getCommandByName(name))
    UIContext::instance()->executeCommand(cmd, params);
}

} // anonymous namespace

class MobileActionButton : public ui::Button {
public:
  MobileActionButton(const std::string& label, MobileIcon icon = MobileIcon::None, int weight = 10)
    : ui::Button(label)
    , m_icon(icon)
    , m_weight(weight)
  {
    setFocusStop(false);
  }

  int weight() const { return m_weight; }
  void setWeight(int w) { m_weight = w; }

protected:
  void onPaint(ui::PaintEvent& ev) override
  {
    Graphics* g = ev.graphics();
    SkinTheme* theme = static_cast<SkinTheme*>(this->theme());
    Rect rc = clientBounds();
    int s = ui::guiscale();

    SkinPartPtr part;
    gfx::Color face;
    if (isSelected() || hasCapture()) {
      part = theme->parts.toolbuttonHot();
      face = theme->colors.buttonHotFace();
    }
    else {
      part = theme->parts.buttonNormal();
      face = theme->colors.buttonNormalFace();
    }
    theme->drawRect(g, rc, part.get(), face);

    gfx::Color fg = (isSelected() || hasCapture())
      ? theme->colors.buttonSelectedText()
      : theme->colors.buttonNormalText();

    const std::string& lbl = text();
    int txtW = lbl.empty() ? 0 : font()->textLength(lbl);
    int txtH = font()->height();
    int iconW = (m_icon == MobileIcon::None) ? 0 : (10 * s);
    int gap = (!lbl.empty() && iconW > 0) ? (3 * s) : 0;

    // On narrow cells, drop text if icon+text wouldn't fit cleanly
    bool drawTxt = !lbl.empty();
    if (iconW > 0 && drawTxt && (iconW + gap + txtW > rc.w - 4 * s)) {
      if (m_icon == MobileIcon::ColorSwatch || m_icon == MobileIcon::MenuBars ||
          m_icon == MobileIcon::LayersStack || m_icon == MobileIcon::FullscreenCorners) {
        // Keep text only when wide enough, otherwise crisp icon alone
        if (rc.w < iconW + txtW + 2 * s)
          drawTxt = false;
      }
    }
    int totalW = iconW + (drawTxt ? (gap + txtW) : 0);
    int startX = rc.x + (rc.w - totalW) / 2;
    int midY = rc.y + rc.h / 2;

    if (iconW > 0) {
      drawPixelIcon(g, Rect(startX, midY - 5 * s, 10 * s, 10 * s), fg, s);
      startX += iconW + (drawTxt ? gap : 0);
    }

    if (drawTxt) {
      g->drawUIString(lbl, fg, gfx::ColorNone,
                      Point(startX, midY - txtH / 2), false);
    }
  }

private:
  void drawPixelIcon(Graphics* g, const Rect& box, gfx::Color fg, int s)
  {
    switch (m_icon) {
      case MobileIcon::MenuBars: {
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 2*s, 8*s, 1*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 5*s, 8*s, 1*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 8*s, 8*s, 1*s));
        break;
      }
      case MobileIcon::UndoArrow: {
        // Left-pointing arrow head + curved stem
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 4*s, 6*s, 1*s));
        g->fillRect(fg, Rect(box.x + 2*s, box.y + 3*s, 2*s, 1*s));
        g->fillRect(fg, Rect(box.x + 3*s, box.y + 2*s, 1*s, 1*s));
        g->fillRect(fg, Rect(box.x + 2*s, box.y + 5*s, 2*s, 1*s));
        g->fillRect(fg, Rect(box.x + 3*s, box.y + 6*s, 1*s, 1*s));
        g->fillRect(fg, Rect(box.x + 7*s, box.y + 4*s, 2*s, 4*s));
        g->fillRect(fg, Rect(box.x + 4*s, box.y + 8*s, 4*s, 1*s));
        break;
      }
      case MobileIcon::RedoArrow: {
        // Right-pointing arrow head + curved stem
        g->fillRect(fg, Rect(box.x + 3*s, box.y + 4*s, 6*s, 1*s));
        g->fillRect(fg, Rect(box.x + 6*s, box.y + 3*s, 2*s, 1*s));
        g->fillRect(fg, Rect(box.x + 6*s, box.y + 2*s, 1*s, 1*s));
        g->fillRect(fg, Rect(box.x + 6*s, box.y + 5*s, 2*s, 1*s));
        g->fillRect(fg, Rect(box.x + 6*s, box.y + 6*s, 1*s, 1*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 4*s, 2*s, 4*s));
        g->fillRect(fg, Rect(box.x + 2*s, box.y + 8*s, 4*s, 1*s));
        break;
      }
      case MobileIcon::ColorSwatch: {
        gfx::Color bgCol = color_utils::color_for_ui(Preferences::instance().colorBar.bgColor());
        gfx::Color fgCol = color_utils::color_for_ui(Preferences::instance().colorBar.fgColor());
        if (gfx::geta(bgCol) == 0) bgCol = gfx::rgba(110, 110, 110, 255);
        if (gfx::geta(fgCol) == 0) fgCol = gfx::rgba(220, 220, 220, 255);

        Rect bgBox(box.x + 3*s, box.y + 3*s, 6*s, 6*s);
        Rect fgBox(box.x + 1*s, box.y + 1*s, 6*s, 6*s);
        g->fillRect(gfx::rgba(20, 20, 20, 255), bgBox);
        g->fillRect(bgCol, Rect(bgBox).shrink(1*s));
        g->fillRect(gfx::rgba(245, 245, 245, 255), fgBox);
        g->fillRect(fgCol, Rect(fgBox).shrink(1*s));
        break;
      }
      case MobileIcon::SwapColors: {
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 3*s, 8*s, 1*s));
        g->fillRect(fg, Rect(box.x + 7*s, box.y + 2*s, 1*s, 3*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 7*s, 8*s, 1*s));
        g->fillRect(fg, Rect(box.x + 2*s, box.y + 6*s, 1*s, 3*s));
        break;
      }
      case MobileIcon::LayersStack: {
        g->drawRect(fg, Rect(box.x + 1*s, box.y + 2*s, 8*s, 3*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 6*s, 8*s, 1*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 8*s, 8*s, 1*s));
        break;
      }
      case MobileIcon::FullscreenCorners: {
        // 4 corner brackets
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 1*s, 3*s, 1*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 1*s, 1*s, 3*s));
        g->fillRect(fg, Rect(box.x + 6*s, box.y + 1*s, 3*s, 1*s));
        g->fillRect(fg, Rect(box.x + 8*s, box.y + 1*s, 1*s, 3*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 8*s, 3*s, 1*s));
        g->fillRect(fg, Rect(box.x + 1*s, box.y + 6*s, 1*s, 3*s));
        g->fillRect(fg, Rect(box.x + 6*s, box.y + 8*s, 3*s, 1*s));
        g->fillRect(fg, Rect(box.x + 8*s, box.y + 6*s, 1*s, 3*s));
        break;
      }
      default:
        break;
    }
  }

  MobileIcon m_icon;
  int m_weight;
};

static void layoutWeightedRow(ui::Widget* bar, const gfx::Rect& bounds)
{
  int s = ui::guiscale();
  gfx::Rect inner = bounds;
  inner.shrink(bar->border());
  int gap = bar->childSpacing();

  std::vector<MobileActionButton*> vis;
  int totalWeight = 0;
  for (auto* child : bar->children()) {
    if (!child->isVisible())
      continue;
    auto* btn = static_cast<MobileActionButton*>(child);
    vis.push_back(btn);
    totalWeight += std::max(1, btn->weight());
  }
  if (vis.empty())
    return;

  int totalGap = int(vis.size() - 1) * gap;
  int availW = std::max(int(vis.size()) * 8 * s, inner.w - totalGap);
  int accWeight = 0;
  int curX = inner.x;

  for (size_t i = 0; i < vis.size(); ++i) {
    int prevPx = (accWeight * availW) / totalWeight;
    accWeight += std::max(1, vis[i]->weight());
    int nextPx = (accWeight * availW) / totalWeight;
    int w = (i + 1 == vis.size()) ? (inner.x2() - curX) : std::max(8 * s, nextPx - prevPx);
    vis[i]->setBounds(gfx::Rect(curX, inner.y, w, inner.h));
    curX += w + gap;
  }
}

//////////////////////////////////////////////////////////////////////
// MobileTopBar

MobileTopBar::MobileTopBar(MainWindow* mainWindow)
  : ui::Box(ui::HORIZONTAL)
  , m_mainWindow(mainWindow)
{
  int s = ui::guiscale();
  setBorder(gfx::Border(2*s, 2*s, 2*s, 2*s));
  setChildSpacing(2*s);

  SkinTheme* theme = static_cast<SkinTheme*>(this->theme());
  setBgColor(theme->colors.tabActiveFace());

  m_menuBtn = new MobileActionButton("Menu", MobileIcon::MenuBars, 14);
  m_tabBtn = new MobileActionButton("Tab", MobileIcon::None, 12);

  m_newBtn = new MobileActionButton("+ Baru", MobileIcon::None, 16);
  m_openBtn = new MobileActionButton("Buka", MobileIcon::None, 14);
  m_prefsBtn = new MobileActionButton("Setelan", MobileIcon::None, 14);

  m_undoBtn = new MobileActionButton("", MobileIcon::UndoArrow, 10);
  m_redoBtn = new MobileActionButton("", MobileIcon::RedoArrow, 10);
  m_brushDecBtn = new MobileActionButton("-", MobileIcon::None, 8);
  m_brushValBtn = new MobileActionButton("1px", MobileIcon::None, 12);
  m_brushIncBtn = new MobileActionButton("+", MobileIcon::None, 8);
  m_optionsBtn = new MobileActionButton("Opsi", MobileIcon::None, 12);
  m_fullBtn = new MobileActionButton("", MobileIcon::FullscreenCorners, 10);
  m_focusColorBtn = new MobileActionButton("Warna", MobileIcon::ColorSwatch, 14);

  addChild(m_menuBtn);
  addChild(m_tabBtn);
  addChild(m_newBtn);
  addChild(m_openBtn);
  addChild(m_prefsBtn);
  addChild(m_undoBtn);
  addChild(m_redoBtn);
  addChild(m_brushDecBtn);
  addChild(m_brushValBtn);
  addChild(m_brushIncBtn);
  addChild(m_optionsBtn);
  addChild(m_focusColorBtn);
  addChild(m_fullBtn);

  m_menuBtn->Click.connect([this](ui::Event&) {
    m_mainWindow->toggleMobileMenuBar();
  });
  m_tabBtn->Click.connect([this](ui::Event&) {
    openTabSwitcherPopup();
  });
  m_newBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::NewFile);
  });
  m_openBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::OpenFile);
  });
  m_prefsBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::Options);
  });
  m_undoBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::Undo);
  });
  m_redoBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::Redo);
  });
  m_brushDecBtn->Click.connect([this](ui::Event&) {
    stepBrushSize(-1);
  });
  m_brushValBtn->Click.connect([this](ui::Event&) {
    openBrushSizePopup();
  });
  m_brushIncBtn->Click.connect([this](ui::Event&) {
    stepBrushSize(+1);
  });
  m_optionsBtn->Click.connect([this](ui::Event&) {
    m_mainWindow->toggleMobileContextBar();
  });
  m_focusColorBtn->Click.connect([this](ui::Event&) {
    m_mainWindow->toggleColorBar();
  });
  m_fullBtn->Click.connect([this](ui::Event&) {
    m_mainWindow->toggleMobileFocusMode();
  });

  if (App::instance() && App::instance()->activeToolManager()) {
    App::instance()->activeToolManager()->addObserver(this);
    connectToolBrushSignal(App::instance()->activeTool());
  }

  auto& pref = Preferences::instance();
  m_fgColorConn = pref.colorBar.fgColor.AfterChange.connect(
    [this](const app::Color&) { if (m_focusColorBtn) m_focusColorBtn->invalidate(); });
  m_bgColorConn = pref.colorBar.bgColor.AfterChange.connect(
    [this](const app::Color&) { if (m_focusColorBtn) m_focusColorBtn->invalidate(); });
}

MobileTopBar::~MobileTopBar()
{
  if (App::instance() && App::instance()->activeToolManager())
    App::instance()->activeToolManager()->removeObserver(this);
}

void MobileTopBar::connectToolBrushSignal(tools::Tool* tool)
{
  m_brushSizeConn.disconnect();
  if (tool) {
    m_brushSizeConn = Preferences::instance().tool(tool).brush.size.AfterChange.connect(
      [this](const int&) { updateBrushLabel(); });
  }
  updateBrushLabel();
}

void MobileTopBar::onActiveToolChange(tools::Tool* tool)
{
  connectToolBrushSignal(tool);
}

void MobileTopBar::onSelectedToolChange(tools::Tool* tool)
{
  connectToolBrushSignal(tool);
}

void MobileTopBar::updateBrushLabel()
{
  if (!m_brushValBtn)
    return;
  tools::Tool* tool = App::instance() ? App::instance()->activeTool() : nullptr;
  int sz = tool ? Preferences::instance().tool(tool).brush.size() : 1;
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%dpx", sz);
  m_brushValBtn->setText(buf);
  m_brushValBtn->invalidate();
}

void MobileTopBar::stepBrushSize(int delta)
{
  Params p;
  p.set("change", delta > 0 ? "increment-size" : "decrement-size");
  execNamedCommand(CommandId::ChangeBrush, p);
  updateBrushLabel();
}

void MobileTopBar::openBrushSizePopup()
{
  tools::Tool* tool = App::instance() ? App::instance()->activeTool() : nullptr;
  if (!tool)
    return;

  Menu menu;
  int curSize = Preferences::instance().tool(tool).brush.size();
  const int presets[] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64 };
  for (int sz : presets) {
    char label[32];
    std::snprintf(label, sizeof(label), "%s%d px", (sz == curSize ? "* " : "  "), sz);
    MenuItem* item = new MenuItem(label);
    item->Click.connect([this, tool, sz]() {
      Preferences::instance().tool(tool).brush.size(sz);
      updateBrushLabel();
    });
    menu.addChild(item);
  }

  gfx::Rect b = m_brushValBtn->bounds();
  menu.showPopup(gfx::Point(b.x, b.y2()));
}

void MobileTopBar::openTabSwitcherPopup()
{
  Workspace* ws = m_mainWindow->getWorkspace();
  WorkspaceTabs* tabs = m_mainWindow->getTabsBar();
  if (!ws || !tabs)
    return;

  Menu menu;

  MenuItem* homeItem = new MenuItem(m_mainWindow->isHomeSelected() ? "* Beranda (Home)" : "  Beranda (Home)");
  homeItem->Click.connect([this]() {
    m_mainWindow->showHome();
  });
  menu.addChild(homeItem);

  WorkspaceView* active = ws->activeView();
  int docIdx = 1;
  for (WorkspaceView* view : *ws) {
    auto* docView = dynamic_cast<DocumentView*>(view);
    if (!docView)
      continue;
    TabView* tv = static_cast<TabView*>(docView);
    bool isModified = m_mainWindow->isTabModified(tabs, tv);
    std::string prefix = (view == active) ? "* " : "  ";
    std::string title = prefix + base::convert_to<std::string>(docIdx++) + ". " + tv->getTabText();
    if (isModified)
      title += " [belum disimpan]";

    MenuItem* item = new MenuItem(title);
    item->Click.connect([tabs, tv]() {
      tabs->selectTab(tv);
    });
    menu.addChild(item);
  }

  menu.addChild(new MenuSeparator());

  MenuItem* newSpr = new MenuItem("+ Kanvas Baru...");
  newSpr->Click.connect([]() { execNamedCommand(CommandId::NewFile); });
  menu.addChild(newSpr);

  MenuItem* openSpr = new MenuItem("Buka File...");
  openSpr->Click.connect([]() { execNamedCommand(CommandId::OpenFile); });
  menu.addChild(openSpr);

  if (dynamic_cast<DocumentView*>(active)) {
    MenuItem* saveSpr = new MenuItem("Simpan (Save)");
    saveSpr->Click.connect([]() { execNamedCommand(CommandId::SaveFile); });
    menu.addChild(saveSpr);

    MenuItem* exportSpr = new MenuItem("Simpan Sebagai / Export...");
    exportSpr->Click.connect([]() { execNamedCommand(CommandId::SaveFileCopyAs); });
    menu.addChild(exportSpr);

    MenuItem* closeSpr = new MenuItem("Tutup Tab Aktif");
    closeSpr->Click.connect([]() { execNamedCommand(CommandId::CloseFile); });
    menu.addChild(closeSpr);
  }

  menu.addChild(new MenuSeparator());

  MenuItem* optItem = new MenuItem("Preferensi / Pengaturan...");
  optItem->Click.connect([]() { execNamedCommand(CommandId::Options); });
  menu.addChild(optItem);

  gfx::Rect b = m_tabBtn->bounds();
  menu.showPopup(gfx::Point(b.x, b.y2()));
}

void MobileTopBar::refreshState()
{
  Workspace* ws = m_mainWindow->getWorkspace();
  bool hasDoc = ws && (dynamic_cast<DocumentView*>(ws->activeView()) != nullptr);
  bool focusMode = m_mainWindow->isMobileFocusMode();

  // Count open documents so the Tab button shows how many canvases are open!
  int docCount = 0;
  if (ws) {
    for (WorkspaceView* v : *ws) {
      if (dynamic_cast<DocumentView*>(v))
        ++docCount;
    }
  }
  if (docCount > 0) {
    char tbuf[24];
    std::snprintf(tbuf, sizeof(tbuf), "Tab(%d)", docCount);
    m_tabBtn->setText(tbuf);
  }
  else {
    m_tabBtn->setText("Tab");
  }

  if (focusMode && hasDoc) {
    m_menuBtn->setVisible(false);
    m_tabBtn->setVisible(false);
    m_newBtn->setVisible(false);
    m_openBtn->setVisible(false);
    m_prefsBtn->setVisible(false);

    m_undoBtn->setVisible(true);
    m_redoBtn->setVisible(true);
    m_brushDecBtn->setVisible(true);
    m_brushValBtn->setVisible(true);
    m_brushIncBtn->setVisible(true);
    m_optionsBtn->setVisible(false);
    m_focusColorBtn->setVisible(true);
    m_focusColorBtn->setSelected(m_mainWindow->isColorBarVisible());
    m_fullBtn->setVisible(true);
    m_fullBtn->setText("Keluar");
    m_fullBtn->setWeight(16);
    m_fullBtn->setSelected(true);
  }
  else if (hasDoc) {
    m_menuBtn->setVisible(true);
    m_menuBtn->setSelected(m_mainWindow->getMenuBar() && m_mainWindow->getMenuBar()->isVisible());
    m_tabBtn->setVisible(true);

    m_newBtn->setVisible(false);
    m_openBtn->setVisible(false);
    m_prefsBtn->setVisible(false);

    m_undoBtn->setVisible(true);
    m_redoBtn->setVisible(true);
    m_brushDecBtn->setVisible(true);
    m_brushValBtn->setVisible(true);
    m_brushIncBtn->setVisible(true);
    m_optionsBtn->setVisible(true);
    m_optionsBtn->setSelected(m_mainWindow->getContextBar() && m_mainWindow->getContextBar()->isVisible());
    m_focusColorBtn->setVisible(false);
    m_fullBtn->setVisible(true);
    m_fullBtn->setText("");
    m_fullBtn->setWeight(10);
    m_fullBtn->setSelected(false);
  }
  else {
    // HomeView active
    m_menuBtn->setVisible(true);
    m_menuBtn->setSelected(m_mainWindow->getMenuBar() && m_mainWindow->getMenuBar()->isVisible());
    m_tabBtn->setVisible(docCount > 0);
    m_newBtn->setVisible(true);
    m_openBtn->setVisible(true);
    m_prefsBtn->setVisible(true);

    m_undoBtn->setVisible(false);
    m_redoBtn->setVisible(false);
    m_brushDecBtn->setVisible(false);
    m_brushValBtn->setVisible(false);
    m_brushIncBtn->setVisible(false);
    m_optionsBtn->setVisible(false);
    m_focusColorBtn->setVisible(false);
    m_fullBtn->setVisible(false);
  }

  updateBrushLabel();
  layout();
  invalidate();
}

void MobileTopBar::onSizeHint(ui::SizeHintEvent& ev)
{
  int s = ui::guiscale();
  ev.setSizeHint(gfx::Size(0, 24 * s));
}

void MobileTopBar::onResize(ui::ResizeEvent& ev)
{
  setBoundsQuietly(ev.bounds());
  layoutWeightedRow(this, ev.bounds());
}

//////////////////////////////////////////////////////////////////////
// MobileBottomBar

MobileBottomBar::MobileBottomBar(MainWindow* mainWindow)
  : ui::Box(ui::HORIZONTAL)
  , m_mainWindow(mainWindow)
{
  int s = ui::guiscale();
  setBorder(gfx::Border(2*s, 1*s, 2*s, 1*s));
  setChildSpacing(2*s);

  SkinTheme* theme = static_cast<SkinTheme*>(this->theme());
  setBgColor(theme->colors.tabActiveFace());

  m_colorBtn = new MobileActionButton("Warna", MobileIcon::ColorSwatch, 18);
  m_swapBtn = new MobileActionButton("", MobileIcon::SwapColors, 10);
  m_layerBtn = new MobileActionButton("Layer", MobileIcon::LayersStack, 18);
  m_addLayerBtn = new MobileActionButton("+Lyr", MobileIcon::None, 12);
  m_addFrameBtn = new MobileActionButton("+Frm", MobileIcon::None, 12);
  m_playBtn = new MobileActionButton("Play", MobileIcon::None, 12);
  m_fitBtn = new MobileActionButton("Fit", MobileIcon::None, 11);

  addChild(m_colorBtn);
  addChild(m_swapBtn);
  addChild(m_layerBtn);
  addChild(m_addLayerBtn);
  addChild(m_addFrameBtn);
  addChild(m_playBtn);
  addChild(m_fitBtn);

  m_colorBtn->Click.connect([this](ui::Event&) {
    m_mainWindow->toggleMobileColorDrawer();
  });
  m_swapBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::SwitchColors);
  });
  m_layerBtn->Click.connect([this](ui::Event&) {
    m_mainWindow->toggleMobileTimelineDrawer();
  });
  m_addLayerBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::NewLayer);
  });
  m_addFrameBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::NewFrame);
  });
  m_playBtn->Click.connect([](ui::Event&) {
    execNamedCommand(CommandId::PlayAnimation);
  });
  m_fitBtn->Click.connect([](ui::Event&) {
    Params p;
    p.set("action", "fit");
    execNamedCommand(CommandId::Zoom, p);
  });

  auto& pref = Preferences::instance();
  m_fgColorConn = pref.colorBar.fgColor.AfterChange.connect(
    [this](const app::Color&) { if (m_colorBtn) m_colorBtn->invalidate(); });
  m_bgColorConn = pref.colorBar.bgColor.AfterChange.connect(
    [this](const app::Color&) { if (m_colorBtn) m_colorBtn->invalidate(); });
}

MobileBottomBar::~MobileBottomBar() = default;

void MobileBottomBar::refreshState()
{
  m_colorBtn->setSelected(m_mainWindow->isColorBarVisible());
  m_layerBtn->setSelected(m_mainWindow->getTimelineVisibility());
  layout();
  invalidate();
}

void MobileBottomBar::onSizeHint(ui::SizeHintEvent& ev)
{
  int s = ui::guiscale();
  ev.setSizeHint(gfx::Size(0, 23 * s));
}

void MobileBottomBar::onResize(ui::ResizeEvent& ev)
{
  setBoundsQuietly(ev.bounds());
  layoutWeightedRow(this, ev.bounds());
}

} // namespace app
