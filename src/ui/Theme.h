#pragma once
// Colours and the dark style sheet shared by all widgets.

#include "core/Types.h"

#include <QColor>
#include <QString>

class QApplication;

namespace dr::ui::theme {

// Interface
inline const QColor Window{0x0b, 0x11, 0x20};
inline const QColor Panel{0x11, 0x18, 0x27};
inline const QColor PanelAlt{0x16, 0x20, 0x33};
inline const QColor Border{0x24, 0x32, 0x4a};
inline const QColor Text{0xe5, 0xe9, 0xf0};
inline const QColor Muted{0x8b, 0x98, 0xad};
inline const QColor Accent{0xff, 0x8a, 0x3d};  // orange: incidents, history mode
inline const QColor Danger{0xef, 0x44, 0x44};
inline const QColor Warning{0xf5, 0x9e, 0x0b};
inline const QColor Select{0x38, 0xbd, 0xf8};  // cyan selection highlight
inline const QColor Ok{0x22, 0xc5, 0x5e};
inline const QColor Info{0x60, 0xa5, 0xfa};

// City canvas
inline const QColor Ground{0x0d, 0x14, 0x1f};
inline const QColor Block{0x13, 0x1e, 0x2d};
inline const QColor Road{0x26, 0x31, 0x42};
inline const QColor RoadEdge{0x33, 0x41, 0x55};
inline const QColor LaneMark{0x55, 0x63, 0x78};

QColor buildingFill(BuildingType type);
QColor eventColor(EventType type);
QString styleSheet();
void apply(QApplication& app);

} // namespace dr::ui::theme
