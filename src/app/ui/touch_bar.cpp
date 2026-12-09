#include "touch_bar.h"
#include "app/pref/preferences.h"
#include "app/ui/skin/skin_theme.h"
#include "app/ui/toolbar.h"
#include "app/ui_context.h"
#include "gfx/color.h"
#include "gfx/fwd.h"
#include "ui/base.h"
#include "ui/box.h"
#include "ui/button.h"
#include "ui/event.h"
#include "ui/resize_event.h"
#include "ui/size_hint_event.h"
#include "ui/system.h"
#include "ui/theme.h"
#include "ui/widget_type.h"
#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <vector>

namespace app {

static std::vector<TouchBar*> touchbars;
static std::vector<std::string> touchOrder;
static std::map<std::string, const Key*> touches;

class Touch {
public:
  TouchBar& touchbar;
  std::shared_ptr<ui::Button> button;
  std::string label;

  Touch(TouchBar& touchbar, const std::string& label) : touchbar{touchbar}, label{label} {
    button = std::make_shared<ui::Button>(label);
    button->setFocusStop(false);
    touchbar.addChild(button.get());
    button->Click.connect([&](auto&){activate();});
  }

  ~Touch() {
    if (button && button->parent() == &touchbar)
      touchbar.removeChild(button.get());
  }

  void activate() {
    const Key* key{};
    for (auto candidate : *KeyboardShortcuts::instance()) {
      if (candidate->label() == label) {
        key = candidate;
        break;
      }
    }
    if (!key)
      return;

    switch (key->type()) {
    case KeyType::Quicktool:
    case KeyType::Tool: {
      ToolBar::instance()->selectTool(key->tool());
      break;
    }
    case KeyType::Command: {
      UIContext::instance()->executeCommand(key->command(), key->params());
      break;
    }
    }
  }
};

std::shared_ptr<TouchBar> TouchBar::create(int align) {
  return std::shared_ptr<TouchBar>{new TouchBar(align)};
}

TouchBar::TouchBar(int align) : ui::Box{align} {
  touchbars.push_back(this);
  int pad = 2 * ui::guiscale();
  setBorder({pad, pad, pad, pad});
  setChildSpacing(2 * ui::guiscale());
  auto theme = static_cast<skin::SkinTheme*>(this->theme());
  setBgColor(theme->colors.tabActiveFace());
  for (const auto& lbl : touchOrder) {
    if (touches.find(lbl) != touches.end())
      m_touches[lbl] = std::make_shared<Touch>(*this, lbl);
  }
  internalOrganize();
}

TouchBar::~TouchBar()
{
  auto it = std::find(touchbars.begin(), touchbars.end(), this);
  if (it != touchbars.end())
    touchbars.erase(it);
}

void TouchBar::updateOrientation(int align)
{
  if (this->align() == align)
    return;
  setAlign(align);
  internalOrganize();
}

void TouchBar::removeTouch(const std::string &label)
{
  auto it = touches.find(label);
  if (it == touches.end())
    return;
  touches.erase(it);
  touchOrder.erase(std::remove(touchOrder.begin(), touchOrder.end(), label), touchOrder.end());
  for (auto touchbar : touchbars) {
    touchbar->internalRemoveTouch(label);
    touchbar->internalOrganize();
  }
}

void TouchBar::organize()
{
  for (auto touchbar : touchbars)
    touchbar->internalOrganize();
}

void TouchBar::internalRemoveTouch(const std::string &label) {
  auto it = m_touches.find(label);
  if (it == m_touches.end()) {
    return;
  }
  if (it->second->button->parent() == this)
    removeChild(it->second->button.get());
  m_touches.erase(it);
}

void TouchBar::internalAddTouch(const std::string &label)
{
  m_touches[label] = std::make_shared<Touch>(*this, label);
}

static gfx::Size calcTouchButtonMetrics(ui::Button& button)
{
  int scale = ui::guiscale();
#if defined(ANDROID)
  int padX = 5 * scale;
  int padY = 5 * scale;
  int minW = 24 * scale;
  int minH = 18 * scale;
#else
  int padX = 3 * scale;
  int padY = 2 * scale;
  int minW = 18 * scale;
  int minH = 14 * scale;
#endif
  int w = std::max(minW, button.textWidth() + button.border().width() + padX * 2);
  int h = std::max(minH, button.textHeight() + button.border().height() + padY * 2);
  return gfx::Size(w, h);
}

void TouchBar::onSizeHint(ui::SizeHintEvent& ev)
{
  if (m_touches.empty() || touchOrder.empty()) {
    ev.setSizeHint(gfx::Size(0, 0));
    return;
  }

  bool horiz = (align() & ui::HORIZONTAL) != 0;
  int spacing = childSpacing();
  int maxBtnW = 0;
  int maxBtnH = 0;
  int totalW = 0;
  int count = 0;

  for (const auto& lbl : touchOrder) {
    auto it = m_touches.find(lbl);
    if (it == m_touches.end())
      continue;
    gfx::Size sz = calcTouchButtonMetrics(*it->second->button);
    maxBtnW = std::max(maxBtnW, sz.w);
    maxBtnH = std::max(maxBtnH, sz.h);
    totalW += sz.w;
    ++count;
  }

  if (count == 0) {
    ev.setSizeHint(gfx::Size(0, 0));
    return;
  }

  if (horiz) {
    int availW = std::max(120 * ui::guiscale(), ui::display_w() - border().width());
    int rows = 1;
    int curX = 0;
    for (const auto& lbl : touchOrder) {
      auto it = m_touches.find(lbl);
      if (it == m_touches.end())
        continue;
      gfx::Size sz = calcTouchButtonMetrics(*it->second->button);
      if (curX > 0 && curX + sz.w > availW) {
        ++rows;
        curX = sz.w + spacing;
      }
      else {
        curX += sz.w + spacing;
      }
    }
    int w = std::min(availW, totalW + (count - 1) * spacing) + border().width();
    int h = rows * maxBtnH + (rows - 1) * spacing + border().height();
    ev.setSizeHint(gfx::Size(w, h));
  }
  else {
    int availH = std::max(100 * ui::guiscale(), ui::display_h() - border().height());
    int perCol = std::max(1, (availH + spacing) / std::max(1, maxBtnH + spacing));
    int cols = (count + perCol - 1) / perCol;
    int rowsInFirstCol = std::min(count, perCol);
    int w = cols * maxBtnW + (cols - 1) * spacing + border().width();
    int h = rowsInFirstCol * maxBtnH + (rowsInFirstCol - 1) * spacing + border().height();
    ev.setSizeHint(gfx::Size(w, h));
  }
}

void TouchBar::onResize(ui::ResizeEvent& ev)
{
  setBoundsQuietly(ev.bounds());

  gfx::Rect rc = childrenBounds();
  if (rc.isEmpty() || touchOrder.empty())
    return;

  bool horiz = (align() & ui::HORIZONTAL) != 0;
  int spacing = childSpacing();
  int maxBtnW = 0;
  int maxBtnH = 0;

  for (const auto& lbl : touchOrder) {
    auto it = m_touches.find(lbl);
    if (it == m_touches.end())
      continue;
    gfx::Size sz = calcTouchButtonMetrics(*it->second->button);
    maxBtnW = std::max(maxBtnW, sz.w);
    maxBtnH = std::max(maxBtnH, sz.h);
  }

  if (horiz) {
    int x = rc.x;
    int y = rc.y;
    for (const auto& lbl : touchOrder) {
      auto it = m_touches.find(lbl);
      if (it == m_touches.end())
        continue;
      auto& btn = *it->second->button;
      gfx::Size sz = calcTouchButtonMetrics(btn);
      if (x > rc.x && x + sz.w > rc.x2()) {
        x = rc.x;
        y += maxBtnH + spacing;
      }
      btn.setBounds(gfx::Rect(x, y, sz.w, maxBtnH));
      x += sz.w + spacing;
    }
  }
  else {
    int x = rc.x;
    int y = rc.y;
    for (const auto& lbl : touchOrder) {
      auto it = m_touches.find(lbl);
      if (it == m_touches.end())
        continue;
      auto& btn = *it->second->button;
      if (y > rc.y && y + maxBtnH > rc.y2()) {
        y = rc.y;
        x += maxBtnW + spacing;
      }
      btn.setBounds(gfx::Rect(x, y, maxBtnW, maxBtnH));
      y += maxBtnH + spacing;
    }
  }
}

void TouchBar::internalOrganize()
{
  for (const auto& lbl : touchOrder) {
    auto it = m_touches.find(lbl);
    if (it == m_touches.end())
      continue;
    auto& button = *it->second->button;
    if (button.parent() == this)
      removeChild(&button);
  }

  for (const auto& lbl : touchOrder) {
    auto it = m_touches.find(lbl);
    if (it == m_touches.end())
      continue;
    addChild(it->second->button.get());
  }

  if (parent())
    parent()->layout();
  else
    layout();
  invalidate();
}

void TouchBar::addTouch(const Key& key) {
  auto& label = key.label();
  if (label.empty())
    return;
  if (auto it = touches.find(label); it != touches.end()) {
    touches.erase(it);
    for (auto touchbar : touchbars)
      touchbar->internalRemoveTouch(label);
  }
  else {
    touchOrder.push_back(label);
  }
  touches[label] = &key;
  for (auto touchbar : touchbars) {
    touchbar->internalAddTouch(label);
    touchbar->internalOrganize();
  }
}

}
