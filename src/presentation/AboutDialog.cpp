#include "presentation/AboutDialog.h"

#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>

namespace odontary::ui
{

AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("About Odontary"));
    auto* logo = new QLabel;
    logo->setPixmap(QPixmap(QStringLiteral(":/icons/app-icon-128.png")));
    logo->setAlignment(Qt::AlignTop);

    auto* text =
        new QLabel(tr("<h2>Odontary</h2>"
                      "<p><b>Better dental data. Better AI.</b></p>"
                      "<p>Version %1<br>Qt %2</p>"
                      "<p>Dental imaging annotation and dataset engineering workstation.</p>"
                      "<p><b>Research and dataset engineering tool.</b> Odontary is not an autonomous diagnostic system, "
                      "is not a certified medical device and makes no diagnostic or treatment claims.</p>"
                      "<p><a href=\"https://github.com/eulercodes/Odontary\">github.com/eulercodes/Odontary</a></p>")
                       .arg(QCoreApplication::applicationVersion(), QString::fromLatin1(qVersion())));
    text->setWordWrap(true);
    text->setOpenExternalLinks(true);
    text->setMinimumWidth(380);

    auto* row = new QHBoxLayout;
    row->addWidget(logo);
    row->addWidget(text, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(row);
    layout->addWidget(buttons);
}

} // namespace odontary::ui
