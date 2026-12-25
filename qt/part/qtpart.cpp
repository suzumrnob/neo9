// qtpart: ほかの言語のために、本物の Qt の部品を動かすプログラム。qtlib (qtlib.c) が横で始め、パイプで話す。
// Qt の「名前で部品を操作する仕組み」(メタオブジェクト) を使うので、属性、スロット、シグナルは Qt の説明書の名前がそのまま使える
//   来るもの: 長さ (4 バイト) 命令 0 引数 0 引数 ...   返すもの: 長さ 種類 (r 返事 / e できごと) 値
#include <QtWidgets>
#include <os9.h>

static QHash<int, QPointer<QObject>> things;
static QHash<QObject *, int> ids;
static QHash<int, QListWidgetItem *> rows;
static int last = 0;
static int parent_ = 0;

static void frame(char kind, const QByteArray &b)
{
    QByteArray out;
    quint32 n = b.size() + 1;
    out.append((const char *)&n, 4);
    out.append(kind);
    out.append(b);
    for (int at = 0; at < out.size();) {
        int r = I_Write(1, out.constData() + at, out.size() - at);
        if (r <= 0) exit(0);
        at += r;
    }
}

static int keep(QObject *o)
{
    if (!o) return 0;
    auto it = ids.find(o);
    if (it != ids.end()) return *it;
    things[++last] = o;
    ids[o] = last;
    QObject::connect(o, &QObject::destroyed, [o] { ids.remove(o); });
    return last;
}

// 値を文字にする。1 文字目は種類: n なし b 真偽 i 整数 d 小数 s 文字 o 部品
static QByteArray say(const QVariant &v)
{
    if (!v.isValid()) return "n";
    int t = v.typeId();
    if (t == QMetaType::Bool) return v.toBool() ? "b1" : "b0";
    if (t == QMetaType::Int || t == QMetaType::UInt || t == QMetaType::LongLong || (v.metaType().flags() & QMetaType::IsEnumeration)) return "i" + QByteArray::number(v.toLongLong());
    if (t == QMetaType::Double || t == QMetaType::Float) return "d" + QByteArray::number(v.toDouble(), 'g', 17);
    if (v.metaType().flags() & QMetaType::PointerToQObject) { auto o = v.value<QObject *>(); return o ? "o" + QByteArray::number(keep(o)) : QByteArray("n"); }
    if (t == QMetaType::QStringList) return "s" + v.toStringList().join('\n').toUtf8();
    if (t == QMetaType::QSize) return "s" + QByteArray::number(v.toSize().width()) + "," + QByteArray::number(v.toSize().height());
    if (t == QMetaType::QDate) return "s" + v.toDate().toString(Qt::ISODate).toUtf8();
    if (t == QMetaType::QTime) return "s" + v.toTime().toString(Qt::ISODate).toUtf8();
    if (t == QMetaType::QColor) return "s" + v.value<QColor>().name().toUtf8();
    return "s" + v.toString().toUtf8();
}

static QString bad;                 // まちがいの説明。Qt は例外なしで組み立ててあるので、ここに置いて戻る
#define FAIL(x, r) { bad = (x); return r; }

static bool isInt(const QString &s) { bool ok; s.toInt(&ok); return ok; }

// 文字から、相手の型の値を作る
static QVariant make(const QString &s, QMetaType t)
{
    int id = t.id();
    if (t.flags() & QMetaType::PointerToQObject) {
        QObject *o = things.value(s.toInt());
        QVariant v(t, nullptr);
        *(QObject **)v.data() = o;
        return v;
    }
    if (id == QMetaType::Bool) return s != "0" && s != "false" && !s.isEmpty();
    if (id == QMetaType::QSize) { auto l = s.split(','); return QSize(l.value(0).toInt(), l.value(1).toInt()); }
    if (id == QMetaType::QFont) { QFont f = QApplication::font(); for (auto &x : s.split(' ', Qt::SkipEmptyParts)) { if (x == "bold") f.setBold(true); else if (x == "italic") f.setItalic(true); else if (x == "mono") f.setFamily("DejaVu Sans Mono"); else if (x.toDouble() > 0) f.setPointSizeF(x.toDouble()); } return f; }
    if (id == QMetaType::QIcon) return QIcon(s);
    if (id == QMetaType::QPixmap) return QPixmap(s);
    if (id == QMetaType::QKeySequence) return QKeySequence(s);
    if (id == QMetaType::QDate) return QDate::fromString(s, Qt::ISODate);
    if (id == QMetaType::QTime) return QTime::fromString(s);
    if (id == QMetaType::QStringList) return s.split('\n');
    QVariant v(s);
    if (t.flags() & QMetaType::IsEnumeration) { int n = s.toInt(); v = QVariant(t, &n); return v; }
    if (!v.convert(t)) return QVariant();
    return v;
}

static QString names(QObject *o)
{
    QStringList l;
    for (auto m = o->metaObject(); m && l.size() < 24; m = m->superClass())
        for (int i = m->propertyOffset(); i < m->propertyCount() && l.size() < 24; i++) l << m->property(i).name();
    return l.join(", ");
}

static void set(QObject *o, const QString &name, const QString &value)
{
    auto w = qobject_cast<QWidget *>(o);
    if (w && name == "layout") { if (auto l = qobject_cast<QLayout *>(things.value(value.toInt()).data())) { w->setLayout(l); return; } }
    if (w && name == "styleSheet") { w->setStyleSheet(value); return; }
    auto m = o->metaObject();
    int i = m->indexOfProperty(name.toUtf8());
    if (i < 0) FAIL(QString("%1 に %2 という属性はありません\n  あるもの: %3").arg(m->className(), name, names(o)), )
    auto p = m->property(i);
    if (!p.isWritable()) FAIL(QString("%1 の %2 は、読むだけの属性です").arg(m->className(), name), )
    QVariant v;
    if (p.isEnumType() && !isInt(value)) {
        QString s = value;                                          // "AlignCenter" "AlignRight|AlignTop"
        bool ok = false;
        int n = p.isFlagType() ? p.enumerator().keysToValue(s.toUtf8(), &ok) : p.enumerator().keyToValue(s.toUtf8(), &ok);
        if (!ok) { QStringList l; for (int k = 0; k < p.enumerator().keyCount() && k < 16; k++) l << p.enumerator().key(k); FAIL(QString("%1 の %2 に %3 はありません\n  あるもの: %4").arg(m->className(), name, value, l.join(", ")), ) }
        v = n;
    } else {
        v = make(value, p.metaType());
    }
    if (!v.isValid() || !p.write(o, v)) FAIL(QString("%1 の %2 に、%3 は入りません (型は %4)").arg(m->className(), name, value, p.typeName()), )
}

static QObject *create(const QString &c, QObject *p)
{
    auto w = qobject_cast<QWidget *>(p);
#define K(T) if (c == #T) return new T(w);
#define L(T) if (c == #T) return w ? new T(w) : new T();
    K(QWidget) K(QMainWindow) K(QDialog) K(QLabel) K(QPushButton) K(QToolButton) K(QCheckBox) K(QRadioButton) K(QLineEdit) K(QTextEdit) K(QPlainTextEdit) K(QTextBrowser)
    K(QSlider) K(QDial) K(QScrollBar) K(QSpinBox) K(QDoubleSpinBox) K(QProgressBar) K(QComboBox) K(QListWidget) K(QTableWidget) K(QTabWidget) K(QStackedWidget) K(QGroupBox)
    K(QFrame) K(QLCDNumber) K(QCalendarWidget) K(QDateEdit) K(QTimeEdit) K(QSplitter) K(QScrollArea) K(QStatusBar) K(QMenuBar) K(QToolBar) K(QMenu) K(QFontComboBox)
    L(QVBoxLayout) L(QHBoxLayout) L(QGridLayout) L(QFormLayout)
    if (c == "QTimer") return new QTimer(p);
    if (c == "QAction") return new QAction(p);
    return nullptr;
}

// 親の種類に合わせて、中に入れる
static void put(QObject *p, QObject *o, const QStringList &a)
{
    auto w = qobject_cast<QWidget *>(o);
    auto l = qobject_cast<QLayout *>(o);
    if (auto g = qobject_cast<QGridLayout *>(p)) {
        int r = a.value(0, QString::number(g->rowCount())).toInt(), c = a.value(1).toInt(), rs = a.value(2, "1").toInt(), cs = a.value(3, "1").toInt();
        if (w) g->addWidget(w, r, c, rs, cs); else if (l) g->addLayout(l, r, c, rs, cs);
    } else if (auto f = qobject_cast<QFormLayout *>(p)) {
        if (w) { if (a.size()) f->addRow(a[0], w); else f->addRow(w); } else if (l) f->addRow(a.value(0), l);
    } else if (auto b = qobject_cast<QBoxLayout *>(p)) {
        if (w) b->addWidget(w, a.value(0).toInt()); else if (l) b->addLayout(l, a.value(0).toInt());
    } else if (auto t = qobject_cast<QTabWidget *>(p)) t->addTab(w, a.value(0));
    else if (auto m = qobject_cast<QMainWindow *>(p)) { if (auto s = qobject_cast<QStatusBar *>(o)) m->setStatusBar(s); else if (auto t = qobject_cast<QToolBar *>(o)) m->addToolBar(t); else if (auto b = qobject_cast<QMenuBar *>(o)) m->setMenuBar(b); else if (w) m->setCentralWidget(w); }
    else if (auto s = qobject_cast<QSplitter *>(p)) s->addWidget(w);
    else if (auto s = qobject_cast<QStackedWidget *>(p)) s->addWidget(w);
    else if (auto s = qobject_cast<QScrollArea *>(p)) s->setWidget(w);
    else if (auto t = qobject_cast<QToolBar *>(p)) t->addWidget(w);
    else FAIL(QString("%1 の中に %2 は入れられません").arg(p->metaObject()->className(), o->metaObject()->className()), )
}

static QByteArray done(const QVariant &v = QVariant()) { return say(v); }

// スロットでない、よく使う関数
static bool special(QObject *o, const QString &f, const QStringList &a, QByteArray &r)
{
    auto w = qobject_cast<QWidget *>(o);
    auto num = [&](int i) { return a.value(i).toInt(); };
    if (w && f == "resize") { w->resize(num(0), num(1)); r = done(); return true; }
    if (w && f == "setFixedSize") { w->setFixedSize(num(0), num(1)); r = done(); return true; }
    if (f == "add" || f == "addWidget" || f == "addLayout" || f == "addTab" || f == "addRow" || f == "setCentralWidget" || f == "setWidget") {
        QStringList b = a;
        if (f == "addRow" && a.size() > 1) b = { a[1], a[0] };
        QObject *c = things.value(b.value(0).toInt());
        if (!c) FAIL(f + " には、部品を渡します", true)
        b.removeFirst();
        put(o, c, b);
        r = done();
        return true;
    }
    if (auto b = qobject_cast<QBoxLayout *>(o)) { if (f == "addStretch") { b->addStretch(num(0)); r = done(); return true; } if (f == "addSpacing") { b->addSpacing(num(0)); r = done(); return true; } }
    if (auto l = qobject_cast<QLayout *>(o)) if (f == "setContentsMargins") { l->setContentsMargins(num(0), num(1), num(2), num(3)); r = done(); return true; }
    if (auto s = qobject_cast<QSlider *>(o)) if (f == "setRange") { s->setRange(num(0), num(1)); r = done(); return true; }
    if (auto s = qobject_cast<QDial *>(o)) if (f == "setRange") { s->setRange(num(0), num(1)); r = done(); return true; }
    if (auto s = qobject_cast<QSpinBox *>(o)) if (f == "setRange") { s->setRange(num(0), num(1)); r = done(); return true; }
    if (auto c = qobject_cast<QComboBox *>(o)) { if (f == "addItem") { c->addItem(a.value(0)); r = done(); return true; } if (f == "addItems") { c->addItems(a); r = done(); return true; } if (f == "itemText") { r = done(c->itemText(num(0))); return true; } }
    if (auto l = qobject_cast<QListWidget *>(o)) {
        if (f == "addItem") { l->addItem(a.value(0)); r = done(); return true; }
        if (f == "addItems") { l->addItems(a); r = done(); return true; }
        if (f == "itemText") { auto i = l->item(num(0)); r = done(i ? QVariant(i->text()) : QVariant()); return true; }
        if (f == "setItemText") { if (auto i = l->item(num(0))) i->setText(a.value(1)); r = done(); return true; }
        if (f == "setCheckable") { for (int i = 0; i < l->count(); i++) { auto t = l->item(i); if (!t->data(Qt::CheckStateRole).isValid()) t->setCheckState(Qt::Unchecked); } r = done(); return true; }
        if (f == "setChecked") { if (auto i = l->item(num(0))) i->setCheckState(num(1) ? Qt::Checked : Qt::Unchecked); r = done(); return true; }
        if (f == "isChecked") { auto i = l->item(num(0)); r = done(i && i->checkState() == Qt::Checked); return true; }
        if (f == "removeRow" || f == "takeItem") { delete l->takeItem(num(0)); r = done(); return true; }
    }
    if (auto t = qobject_cast<QTableWidget *>(o)) {
        if (f == "setHeader" || f == "setHorizontalHeaderLabels") { t->setColumnCount(a.size()); t->setHorizontalHeaderLabels(a); r = done(); return true; }
        if (f == "setCell") { if (num(0) >= t->rowCount()) t->setRowCount(num(0) + 1); t->setItem(num(0), num(1), new QTableWidgetItem(a.value(2))); r = done(); return true; }
        if (f == "cell") { auto i = t->item(num(0), num(1)); r = done(i ? i->text() : QString()); return true; }
    }
    if (auto b = qobject_cast<QMenuBar *>(o)) if (f == "addMenu") { r = done(QVariant::fromValue<QObject *>(b->addMenu(a.value(0)))); return true; }
    if (auto m = qobject_cast<QMainWindow *>(o)) { if (f == "menuBar") { r = done(QVariant::fromValue<QObject *>(m->menuBar())); return true; } if (f == "statusBar") { r = done(QVariant::fromValue<QObject *>(m->statusBar())); return true; } }
    if (w && f == "addAction") { auto x = new QAction(a.value(0), w); if (a.size() > 1) x->setShortcut(QKeySequence(a[1])); w->addAction(x); r = done(QVariant::fromValue<QObject *>(x)); return true; }
    if (auto m = qobject_cast<QMenu *>(o)) if (f == "addSeparator") { m->addSeparator(); r = done(); return true; }
    if (auto t = qobject_cast<QTimer *>(o)) if (f == "start" && a.size()) { t->start(num(0)); r = done(); return true; }
    if (f == "delete") { delete o; r = done(); return true; }
    return false;
}

static QByteArray call(QObject *o, const QString &f, const QStringList &a)
{
    QByteArray r;
    auto m = o->metaObject();
    if (a.isEmpty()) {
        int i = m->indexOfProperty(f.toUtf8());
        if (i >= 0) return say(m->property(i).read(o));
    }
    if (special(o, f, a, r)) return r;
    for (int i = m->methodCount() - 1; i >= 0; i--) {
        auto x = m->method(i);
        if (x.name() != f.toUtf8() || x.parameterCount() != a.size() || x.access() != QMetaMethod::Public) continue;
        QList<QVariant> v;
        void *args[11] = {};
        bool ok = a.size() <= 10;
        for (int k = 0; ok && k < a.size(); k++) { v << make(a[k], x.parameterMetaType(k)); ok = v.last().isValid(); }
        if (!ok) continue;
        QVariant ret = x.returnMetaType().id() == QMetaType::Void ? QVariant() : QVariant(x.returnMetaType(), nullptr);
        args[0] = ret.isValid() ? ret.data() : nullptr;
        for (int k = 0; k < a.size(); k++) args[k + 1] = v[k].data();
        QMetaObject::metacall(o, QMetaObject::InvokeMetaMethod, i, args);
        return say(ret);
    }
    // setTitle("x") を、属性 title への代入としても読む
    if (a.size() == 1 && f.startsWith("set") && f.size() > 3) { set(o, f.mid(3, 1).toLower() + f.mid(4), a[0]); return "n"; }
    FAIL(QString("%1 に %2 はありません (引数 %3 個)\n  属性: %4").arg(m->className(), f).arg(a.size()).arg(names(o)), "n")
}

// シグナルを、パイプへ送る。moc を使わず、番号で受ける
struct Relay : QObject {
    int id; QByteArray name; QList<QMetaType> types;
    int qt_metacall(QMetaObject::Call c, int n, void **a) override
    {
        n = QObject::qt_metacall(c, n, a);
        if (n < 0 || c != QMetaObject::InvokeMetaMethod) return n;
        QByteArray b = QByteArray::number(id) + '\0' + name + '\0';
        if (types.isEmpty()) b += "n"; else b += say(QVariant(types[0], a[1]));
        frame('e', b);
        return -1;
    }
};

static void on(QObject *o, int id, const QString &name)
{
    auto m = o->metaObject();
    int best = -1;
    for (int i = 0; i < m->methodCount(); i++) { auto x = m->method(i); if (x.methodType() == QMetaMethod::Signal && x.name() == name.toUtf8() && (best < 0 || x.parameterCount() > m->method(best).parameterCount())) best = i; }
    if (best < 0) {
        QStringList l;
        for (int i = m->methodCount() - 1; i >= 0 && l.size() < 14; i--) { auto x = m->method(i); if (x.methodType() == QMetaMethod::Signal && !l.contains(x.name())) l << x.name(); }
        FAIL(QString("%1 に %2 というシグナルはありません\n  あるもの: %3").arg(m->className(), name, l.join(", ")), )
    }
    auto r = new Relay;
    r->setParent(o);
    r->id = id;
    r->name = name.toUtf8();
    for (int k = 0; k < m->method(best).parameterCount(); k++) r->types << m->method(best).parameterMetaType(k);
    QMetaObject::connect(o, best, r, QObject::staticMetaObject.methodCount(), Qt::DirectConnection);
}

static QWidget *top() { auto w = QApplication::activeWindow(); if (!w) for (auto x : QApplication::topLevelWidgets()) if (x->isVisible()) w = x; return w; }

static QByteArray handle(const QStringList &a)
{
    auto op = a.value(0);
    auto rest = a.mid(3);
    if (op == "new") {
        QObject *p = things.value(a.value(2).toInt());
        auto pl = qobject_cast<QLayout *>(p);
        QObject *o = create(a.value(1), pl || qobject_cast<QTabWidget *>(p) || qobject_cast<QMainWindow *>(p) ? nullptr : p);
        if (!o) FAIL(a.value(1) + " という部品はありません。つづりを確かめてください (例 QLabel QPushButton QVBoxLayout)", "n")
        if (pl || qobject_cast<QTabWidget *>(p) || qobject_cast<QMainWindow *>(p)) put(p, o, rest);
        return "o" + QByteArray::number(keep(o));
    }
    if (op == "ask") {
        auto kind = a.value(1), title = a.value(2), text = a.value(3), first = a.value(4);
        bool ok = true;
        QVariant v;
        if (kind == "information") QMessageBox::information(top(), title, text);
        else if (kind == "warning") QMessageBox::warning(top(), title, text);
        else if (kind == "question") v = QMessageBox::question(top(), title, text) == QMessageBox::Yes;
        else if (kind == "getText") { auto s = QInputDialog::getText(top(), title, text, QLineEdit::Normal, first, &ok); if (ok) v = s; }
        else if (kind == "getOpenFileName") { auto s = QFileDialog::getOpenFileName(top(), title, text, first); if (!s.isEmpty()) v = s; }
        else if (kind == "getSaveFileName") { auto s = QFileDialog::getSaveFileName(top(), title, text, first); if (!s.isEmpty()) v = s; }
        else if (kind == "getColor") { auto c = QColorDialog::getColor(QColor(text), top(), title); if (c.isValid()) v = c.name(); }
        else FAIL(kind + " という窓はありません", "n")
        return say(v);
    }
    if (op == "quit") { frame('r', "n"); exit(0); }
    int id = a.value(1).toInt();
    QObject *o = things.value(id);
    if (!o) FAIL("その部品は、もうありません", "n")
    if (op == "set") { set(o, a.value(2), a.value(3)); return "n"; }
    if (op == "call") return call(o, a.value(2), rest);
    if (op == "on") { on(o, id, a.value(2)); return "n"; }
    FAIL("わからない命令です: " + op, "n")
}

static bool full(char *p, int n) { while (n > 0) { int r = I_Read(0, p, n); if (r <= 0) return false; p += r; n -= r; } return true; }

static int busy = 0;
static void serve()
{
    if (busy) return;
    busy = 1;
    auto until = F_Tick() + 3;                      // 続けて来るものは、待たずにまとめて片づける
    while (I_GetStt(0, SS_Ready, 0) > 0 || F_Tick() < until) {
        if (I_GetStt(0, SS_Ready, 0) <= 0) { F_Sleep(0.2); continue; }
        quint32 n;
        if (!full((char *)&n, 4) || n > 50000000) exit(0);
        QByteArray b(n, 0);
        if (!full(b.data(), n)) exit(0);
        QStringList a;
        for (auto &x : b.split('\0')) a << QString::fromUtf8(x);
        a.removeLast();
        QByteArray r;
        bad.clear();
        r = handle(a);
        frame('r', bad.isEmpty() ? r : "!" + bad.toUtf8());
        until = F_Tick() + 3;
    }
    busy = 0;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(true);
    parent_ = argc > 1 ? atoi(argv[1]) : 0;
    QTimer t, alive;
    QObject::connect(&t, &QTimer::timeout, serve);
    t.start(8);
    // 呼んだプログラムがなくなったら終わる
    QObject::connect(&alive, &QTimer::timeout, [] { static Prdsc d; if (parent_ && (F_GPrDsc(parent_, &d) < 0 || d.state != 2)) exit(0); });
    alive.start(500);
    QObject::connect(&app, &QApplication::lastWindowClosed, [] { frame('e', QByteArray("0") + '\0' + "closed" + '\0' + "n"); });
    app.exec();
    return 0;
}
