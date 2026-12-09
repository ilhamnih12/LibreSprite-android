// Aseprite UI Library
// Copyright (C) 2001-2015  David Capello
//
// This file is released under the terms of the MIT license.
// Read LICENSE.txt for more information.


#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "ui/link_label.h"

#include "base/launcher.h"
#include "ui/message.h"
#include "ui/system.h"
#include "ui/theme.h"
#include "ui/view.h"

#include <cmath>
#include <cstdlib>

namespace ui {

LinkLabel::LinkLabel(const std::string& urlOrText)
  : CustomLabel(urlOrText)
  , m_url(urlOrText)
{
}

LinkLabel::LinkLabel(const std::string& url, const std::string& text)
  : CustomLabel(text)
  , m_url(url)
{
}

void LinkLabel::setUrl(const std::string& url)
{
  m_url = url;
}

bool LinkLabel::onProcessMessage(Message* msg)
{
  switch (msg->type()) {

    case kSetCursorMessage:
      // TODO theme stuff
      if (isEnabled() && hasMouseOver()) {
        set_mouse_cursor(kHandCursor);
        return true;
      }
      break;

    case kMouseEnterMessage:
    case kMouseLeaveMessage:
      if (isEnabled()) {
        if (hasCapture())
          setSelected(msg->type() == kMouseEnterMessage);

        invalidate();           // TODO theme specific
      }
      break;

    case kMouseMoveMessage:
      if (isEnabled() && hasCapture()) {
#if defined(ANDROID)
        gfx::Point pos = static_cast<MouseMessage*>(msg)->position();
        View* view = nullptr;
        for (Widget* p = parent(); p && !view; p = p->parent())
          view = View::getView(p);
        if (view) {
          if (!m_touchScrolling) {
            int slop = 6 * guiscale();
            if (std::abs(pos.x - m_touchStartPos.x) > slop ||
                std::abs(pos.y - m_touchStartPos.y) > slop) {
              m_touchScrolling = true;
              setSelected(false);
              invalidate();
            }
          }
          if (m_touchScrolling) {
            gfx::Point delta = pos - m_touchLastPos;
            m_touchLastPos = pos;
            view->setViewScroll(view->viewScroll() - delta);
            return true;
          }
        }
#endif
        setSelected(hasMouseOver());
      }
      break;

    case kMouseDownMessage:
      if (isEnabled()) {
#if defined(ANDROID)
        m_touchStartPos = static_cast<MouseMessage*>(msg)->position();
        m_touchLastPos = m_touchStartPos;
        m_touchScrolling = false;
#endif
        captureMouse();
        setSelected(true);
      }
      break;

    case kMouseUpMessage:
      if (hasCapture()) {
#if defined(ANDROID)
        bool wasScrolling = m_touchScrolling;
        m_touchScrolling = false;
#endif
        releaseMouse();

        setSelected(false);
        invalidate();           // TODO theme specific

#if defined(ANDROID)
        if (!wasScrolling && hasMouseOver())
          onClick();
#else
        if (hasMouseOver())
          onClick();
#endif
      }
      break;
  }

  return CustomLabel::onProcessMessage(msg);
}

void LinkLabel::onPaint(PaintEvent& ev)
{
  theme()->paintLinkLabel(ev);
}

void LinkLabel::onClick()
{
  if (!m_url.empty())
    base::launcher::open_url(m_url);

  Click();
}

} // namespace ui
