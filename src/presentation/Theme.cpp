#include "presentation/Theme.h"

#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QStyleFactory>

namespace odontary::ui
{

void applyTheme(QApplication& app, Theme theme)
{
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    const QColor teal(22, 208, 220);
    QPalette p;
    if (theme == Theme::Dark) {
        const QColor window(11, 27, 43);
        const QColor base(8, 20, 33);
        const QColor text(232, 238, 244);
        p.setColor(QPalette::Window, window);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, base);
        p.setColor(QPalette::AlternateBase, QColor(16, 38, 60));
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::Button, QColor(20, 44, 68));
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::ToolTipBase, QColor(16, 38, 60));
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::PlaceholderText, QColor(140, 160, 180));
        p.setColor(QPalette::Highlight, QColor(14, 130, 142));
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::Link, teal);
        p.setColor(QPalette::Disabled, QPalette::Text, QColor(110, 128, 146));
        p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(110, 128, 146));
        p.setColor(QPalette::Disabled, QPalette::WindowText, QColor(110, 128, 146));
    } else {
        p.setColor(QPalette::Window, QColor(238, 242, 246));
        p.setColor(QPalette::WindowText, QColor(11, 27, 43));
        p.setColor(QPalette::Base, Qt::white);
        p.setColor(QPalette::AlternateBase, QColor(244, 247, 250));
        p.setColor(QPalette::Text, QColor(11, 27, 43));
        p.setColor(QPalette::Button, QColor(226, 232, 239));
        p.setColor(QPalette::ButtonText, QColor(11, 27, 43));
        p.setColor(QPalette::Highlight, QColor(11, 138, 150));
        p.setColor(QPalette::HighlightedText, Qt::white);
        p.setColor(QPalette::Link, QColor(11, 138, 150));
    }
    app.setPalette(p);
    app.setStyleSheet(QStringLiteral("QDockWidget::title { padding: 4px 6px; }"
                                     "QHeaderView::section { padding: 3px 6px; }"
                                     "QToolTip { padding: 3px; }"));
}

} // namespace odontary::ui
