// Qt の試験用の小さなアプリ。起きたことを端末に書く (test/qt.test.py から使う)
#include <QtWidgets>
#include "ui_form.h"
class T : public QWidget
{
    Q_OBJECT
public:
    T()
    {
        u.setupUi(this);
        QFile f(":/hi.txt");
        say("qrc", f.open(QFile::ReadOnly) ? f.readAll() : "NG");
        auto *e = new QLineEdit;
        layout()->addWidget(e);
        connect(e, &QLineEdit::textChanged, this, [](const QString &s) { say("text", s); });
        connect(u.box, &QComboBox::currentTextChanged, this, [](const QString &s) { say("box", s); });
        connect(new QShortcut(QKeySequence("Ctrl+Shift+K"), this), &QShortcut::activated, this, &T::hit);
        QTimer::singleShot(50, this, [] { say("timer", "ok"); });
        auto *m = new QFileSystemModel(this);
        connect(m, &QFileSystemModel::directoryLoaded, this, [m](const QString &p) { say("dir", p + (m->rowCount(m->index(p)) > 0 ? " ok" : " empty")); });
        m->setRootPath("/h0/CMDS");
        QImage i(8, 8, QImage::Format_RGB32);
        i.fill(Qt::red);
        QByteArray b;
        QBuffer o(&b);
        o.open(QIODevice::ReadWrite);
        i.save(&o, "PNG");
        say("png", QImage::fromData(b).pixelColor(3, 3).name());
        say("re", QRegularExpression("(\\d+)-(\\d+)").match("a 12-34").captured(2));
        say("json", QJsonDocument::fromJson("{\"a\":[1,2.5,\"\\u3042\"]}").object()["a"].toArray()[2].toString());
        say("save", QCoreApplication::translate("QPlatformTheme", "Save"));
        e->setFocus();
    }
    static void say(const char *k, const QString &v) { printf("[%s %s]\n", k, qPrintable(v)); fflush(stdout); }
private slots:
    void hit() { say("key", "hit"); }
private:
    void closeEvent(QCloseEvent *) override { say("close", "ok"); }
    Ui::Form u;
};
int main(int c, char **v)
{
    QApplication a(c, v);
    T t;
    t.show();
    int r = a.exec();
    T::say("end", QString::number(r));
    return r;
}
#include "main.moc"
