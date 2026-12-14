#include "ui/Theme.h"

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

namespace dr::ui::theme {

QColor buildingFill(BuildingType type)
{
    switch (type) {
    case BuildingType::Residential: return {0x3b, 0x4a, 0x63};
    case BuildingType::Commercial:  return {0x2f, 0x55, 0x5c};
    case BuildingType::Office:      return {0x45, 0x4f, 0x6b};
    case BuildingType::Hospital:    return {0xd8, 0xde, 0xe9};
    case BuildingType::FireStation: return {0x7f, 0x1d, 0x1d};
    case BuildingType::Utility:     return {0x5b, 0x4d, 0x1f};
    }
    return Muted;
}

QColor eventColor(EventType type)
{
    switch (type) {
    case EventType::Fire:                  return Danger;
    case EventType::Accident:              return Accent;
    case EventType::InfrastructureFailure: return QColor(0xc0, 0x84, 0xfc);
    case EventType::Dispatch:              return Info;
    case EventType::Arrival:               return Select;
    case EventType::Resolution:            return Ok;
    }
    return Text;
}

void apply(QApplication& app)
{
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QPalette p;
    p.setColor(QPalette::Window, Window);
    p.setColor(QPalette::WindowText, Text);
    p.setColor(QPalette::Base, Panel);
    p.setColor(QPalette::AlternateBase, PanelAlt);
    p.setColor(QPalette::Text, Text);
    p.setColor(QPalette::Button, PanelAlt);
    p.setColor(QPalette::ButtonText, Text);
    p.setColor(QPalette::Highlight, QColor(0x1e, 0x40, 0x6a));
    p.setColor(QPalette::HighlightedText, Text);
    p.setColor(QPalette::ToolTipBase, PanelAlt);
    p.setColor(QPalette::ToolTipText, Text);
    p.setColor(QPalette::PlaceholderText, Muted);
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(0x55, 0x60, 0x72));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x55, 0x60, 0x72));
    app.setPalette(p);
    app.setFont(QFont(QStringLiteral("Segoe UI"), 9));
    app.setStyleSheet(styleSheet());
}

QString styleSheet()
{
    return QStringLiteral(R"(
QMainWindow, QWidget#central { background: #0b1120; }
QFrame#panel { background: #111827; border: 1px solid #24324a; border-radius: 6px; }
QLabel#panelTitle { color: #8b98ad; font-weight: 600; font-size: 8pt; letter-spacing: 1px; }
QLabel#sectionTitle { color: #e5e9f0; font-weight: 600; font-size: 10pt; }
QLabel#muted { color: #8b98ad; }
QLabel#value { color: #e5e9f0; font-weight: 600; }
QLabel#clock { color: #e5e9f0; font: 600 16pt "Consolas"; }
QLabel#clockHistoric { color: #ff8a3d; font: 600 16pt "Consolas"; }
QLabel#modeLive { color: #0b1120; background: #22c55e; border-radius: 4px; padding: 2px 8px; font-weight: 700; }
QLabel#modeHistoric { color: #0b1120; background: #ff8a3d; border-radius: 4px; padding: 2px 8px; font-weight: 700; }
QLabel#targetBox { background: #162033; border: 1px dashed #33415a; border-radius: 4px; padding: 6px; }
QPushButton { background: #1b2740; border: 1px solid #2c3b57; border-radius: 4px; padding: 5px 10px; color: #e5e9f0; }
QPushButton:hover { background: #22314f; border-color: #3b4f73; }
QPushButton:pressed { background: #15203a; }
QPushButton:disabled { color: #55607a; background: #141c2c; border-color: #1f2a3e; }
QPushButton#primary { background: #c2410c; border-color: #ea580c; font-weight: 600; }
QPushButton#primary:hover { background: #ea580c; }
QPushButton#primary:disabled { background: #3a2418; border-color: #4a2a1a; color: #8a6a5a; }
QPushButton#historic { background: #7c2d12; border-color: #ff8a3d; font-weight: 600; }
QComboBox, QSpinBox { background: #162033; border: 1px solid #2c3b57; border-radius: 4px; padding: 3px 6px; }
QComboBox QAbstractItemView { background: #162033; selection-background-color: #1e406a; }
QListWidget, QTableWidget { background: #0f1625; border: 1px solid #24324a; border-radius: 4px; }
QListWidget::item { padding: 4px; }
QListWidget::item:selected, QTableWidget::item:selected { background: #1e406a; }
QHeaderView::section { background: #162033; color: #8b98ad; border: none; border-bottom: 1px solid #24324a; padding: 4px; }
QSlider::groove:horizontal { height: 6px; background: #24324a; border-radius: 3px; }
QSlider::sub-page:horizontal { background: #ff8a3d; border-radius: 3px; }
QSlider::handle:horizontal { background: #e5e9f0; width: 14px; margin: -5px 0; border-radius: 7px; }
QMenuBar { background: #0b1120; color: #e5e9f0; }
QMenuBar::item:selected { background: #1b2740; }
QMenu { background: #111827; border: 1px solid #24324a; }
QMenu::item:selected { background: #1e406a; }
QStatusBar { background: #0b1120; color: #8b98ad; }
QToolTip { background: #162033; color: #e5e9f0; border: 1px solid #2c3b57; }
QSplitter::handle { background: #0b1120; }
QScrollBar:vertical { background: #0f1625; width: 10px; }
QScrollBar::handle:vertical { background: #2c3b57; border-radius: 4px; min-height: 20px; }
QScrollBar::add-line, QScrollBar::sub-line { height: 0; width: 0; }
)");
}

} // namespace dr::ui::theme
