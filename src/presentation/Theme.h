#pragma once

class QApplication;

namespace odontary::ui
{

enum class Theme { Dark, Light };

void applyTheme(QApplication& app, Theme theme);

} // namespace odontary::ui
