#ifndef DEBUGHOOKS_H
#define DEBUGHOOKS_H

class QWidget;

// COLORSMITH_DEBUG_OPEN=main|gradient|radial|contrast|shortcuts opens that window,
// COLORSMITH_DEBUG_SIZE=WxH sizes it and COLORSMITH_DEBUG_GRAB=<png> saves it and quits.
// COLORSMITH_DEBUG_DARK=1 uses dark colors, COLORSMITH_DEBUG_ICONS=<theme> an icon theme.
namespace DebugHooks {
void prepare(); // before the first window
void run(QWidget *mainWindow);
}

#endif // DEBUGHOOKS_H
