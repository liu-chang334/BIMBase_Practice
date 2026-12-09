#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QVBoxLayout>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QDialog dialog;
    dialog.setWindowTitle(QStringLiteral("布置扫掠体"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, &dialog);
    auto* path = buttons->addButton(QStringLiteral("指定路径"), QDialogButtonBox::ActionRole);
    auto* section = buttons->addButton(QStringLiteral("指定横截面"), QDialogButtonBox::ActionRole);
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("取消"));
    layout->addWidget(buttons);
    QObject::connect(path, &QPushButton::clicked, &dialog, [&] { dialog.done(10); });
    QObject::connect(section, &QPushButton::clicked, &dialog, [&] { dialog.done(11); });
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    return dialog.exec();
}
