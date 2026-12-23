#include "qneo9.h"
#include <QtCore/qdir.h>
#include <QtCore/qfile.h>
#include <QtCore/qtranslator.h>
#include <QtGui/private/qguiapplication_p.h>
#include <QtGui/private/qhighdpiscaling_p.h>
#include <QtGui/private/qinputdevicemanager_p.h>
#include <QtGui/private/qwindow_p.h>
#include <QtGui/qevent.h>
#include <QtGui/qpointingdevice.h>
#include <wasm_simd128.h>
#define OS9(n) __attribute__((import_module("os9"), import_name(n)))
extern "C" {
OS9("F$Win") int N9_Win(void *);
OS9("F$WinCtl") int N9_Ctl(const void *, int op, int a);
OS9("F$ID") int N9_ID(void);
OS9("F$Tick") double N9_Tick(void);
}
// 窓への頼みごとの番号 (win.js と machine.js)
enum { C_Close = 1, C_Title, C_Size, C_Cursor, C_Lock, C_Full, C_Resizable, C_Screen, C_Clip, C_Msg, C_Text, C_Icon, C_Pad, C_Geom, C_Flags, C_Raise, C_Mail, C_Dpr };
QT_BEGIN_NAMESPACE
using namespace Qt::StringLiterals;
QNeo9Integration *QNeo9Integration::self;
static Qt::KeyboardModifiers g_mods;
static Qt::MouseButtons g_buttons;
static QPointer<QWindow> g_under, g_grab;

// ----- 画面 -----
QNeo9Screen::QNeo9Screen() { update(); }
void QNeo9Screen::update()
{
    const int d = N9_Ctl(nullptr, C_Dpr, 0), s = N9_Ctl(nullptr, C_Screen, 0);
    dpr = d > 0 ? d / 1000.0 : 1;
    m_rect = QRect(0, 0, s > 0 ? qRound((s & 65535) * dpr) : 1280, s > 0 ? qRound((s >> 16) * dpr) : 720);
}
QWindow *QNeo9Screen::topLevelAt(const QPoint &p) const
{
    for (int i = windows.size() - 1; i >= 0; --i)
        if (windows[i]->window()->isVisible() && windows[i]->geometry().contains(p))
            return windows[i]->window();
    return nullptr;
}

// ----- 窓 -----
static WId g_ids;
QNeo9Window::QNeo9Window(QWindow *w, QNeo9Screen *s) : QPlatformWindow(w), m_screen(s), m_id(++g_ids)
{
    win = static_cast<N9Win *>(calloc(1, sizeof(N9Win)));
    win->ver = 3;
    win->keepopen = 1;
    win->mx = win->my = -1;
    win->wake = &n9_qt_wake;
    win->ready = 1;
    setWindowFlags(w->flags());
    m_title = w->title().toUtf8();
    win->title = m_title.constData();
    const QSize def = QHighDpi::toNativePixels(QSize(320, 240), w);
    QRect r = initialGeometry(w, w->geometry(), def.width(), def.height());
    r = QHighDpi::toNativePixels(w->geometry(), w).isValid() ? initialGeometry(w, windowGeometry(), def.width(), def.height()) : r;
    if (r.width() < 1 || r.height() < 1)
        r.setSize(def);
    // 場所を決めていない窓は、少しずつずらして置く
    if (!m_popup && !w->transientParent() && qt_window_private(w)->positionAutomatic) {
        static int n;
        const QMargins m = frameMargins();
        const QRect a = screen()->availableGeometry();
        const int step = qRound(28 * m_screen->dpr) * (n++ % 6);
        r.moveTo(qMax(m.left(), (a.width() - r.width()) / 3) + step, m.top() + qRound(72 * m_screen->dpr) + step);
    }
    QPlatformWindow::setGeometry(r);
    buffers();
    m_screen->windows.append(this);
}
QNeo9Window::~QNeo9Window()
{
    if (m_opened)
        N9_Ctl(win, C_Close, 0);
    m_screen->windows.removeAll(this);
    free(win->back);
    free(win);
}
QMargins QNeo9Window::frameMargins() const
{
    if (m_frameless)
        return QMargins();
    const qreal d = m_screen->dpr;
    return QMargins(qRound(6 * d), qRound(35 * d), qRound(6 * d), qRound(6 * d));
}
void QNeo9Window::setWindowFlags(Qt::WindowFlags f)
{
    const Qt::WindowType t = static_cast<Qt::WindowType>(int(f & Qt::WindowType_Mask));
    m_popup = t == Qt::Popup || t == Qt::ToolTip;
    m_frameless = m_popup || t == Qt::SplashScreen || (f & Qt::FramelessWindowHint);
    m_nofocus = m_popup || t == Qt::SplashScreen || (f & Qt::WindowDoesNotAcceptFocus) || (f & Qt::WindowTransparentForInput);
    if (m_opened)
        apply();
}
int QNeo9Window::flagsNow() const
{
    return (m_frameless ? N9_Frameless : 0) | (m_visible ? 0 : N9_Hidden) | (m_popup || (window()->flags() & Qt::WindowStaysOnTopHint) ? N9_Top : 0) | (m_nofocus ? N9_NoFocus : 0);
}
void QNeo9Window::buffers()
{
    const QSize s = geometry().size();
    if (win->back && win->w == s.width() && win->h == s.height())
        return;
    quint32 *old = win->back, *p = static_cast<quint32 *>(malloc(size_t(s.width()) * s.height() * 4));
    const quint32 bg = 0xffefefef;
    for (qsizetype i = 0, n = qsizetype(s.width()) * s.height(); i < n; ++i)
        p[i] = bg;
    if (old)                                    // 大きさを変えた直後にちらつかないよう、前の絵を残す
        for (int y = 0; y < qMin(s.height(), win->h); ++y)
            memcpy(p + qsizetype(y) * s.width(), old + qsizetype(y) * win->w, qMin(s.width(), win->w) * 4);
    win->back = p;
    win->w = s.width();
    win->h = s.height();
    if (m_opened)
        N9_Ctl(win, C_Size, 0);
    free(old);
}
void QNeo9Window::apply()
{
    win->x = geometry().x();
    win->y = geometry().y();
    win->flags = flagsNow();
    if (m_opened)
        N9_Ctl(win, C_Geom, 0);
}
void QNeo9Window::setGeometry(const QRect &rect)
{
    QRect r = rect;
    if (r.width() < 1)
        r.setWidth(1);
    if (r.height() < 1)
        r.setHeight(1);
    r.setSize(r.size().boundedTo(QSize(8192, 8192)));
    const QRect before = geometry();
    QPlatformWindow::setGeometry(r);
    buffers();
    apply();
    QWindowSystemInterface::handleGeometryChange(window(), r);
    if (m_visible && before.size() != r.size())
        QWindowSystemInterface::handleExposeEvent(window(), QRect(QPoint(), r.size()));
}
void QNeo9Window::setVisible(bool on)
{
    if (on && !m_opened && !m_frameless) {      // 狭い画面では、入る大きさまで縮める (部品の最小の大きさまで)
        const QMargins m = frameMargins();
        const QRect a = screen()->availableGeometry().marginsRemoved(m), g = geometry();
        QRect r = g;
        r.setSize(g.size().boundedTo(a.size()).expandedTo(windowMinimumSize()));
        r.moveLeft(qMax(a.left(), qMin(r.left(), a.right() + 1 - r.width())));
        r.moveTop(qMax(a.top(), qMin(r.top(), a.bottom() + 1 - r.height())));
        if (r != g)
            setGeometry(r);
    }
    m_visible = on;
    apply();
    if (on && !m_opened) {
        if (N9_Win(win) < 0) {
            qWarning("neo9: cannot open a window");
            return;
        }
        m_opened = true;
        propagateSizeHints();
    }
    if (on) {
        m_screen->windows.removeAll(this);
        m_screen->windows.append(this);
        if (!m_nofocus)
            QWindowSystemInterface::handleFocusWindowChanged(window(), Qt::ActiveWindowFocusReason);
        QWindowSystemInterface::handleExposeEvent(window(), QRect(QPoint(), geometry().size()));
        if (window()->windowStates() & (Qt::WindowMaximized | Qt::WindowFullScreen))
            setWindowState(window()->windowStates());
    } else {
        QWindowSystemInterface::handleExposeEvent(window(), QRegion());
        if (window() == QGuiApplication::focusWindow()) {      // 閉じたら、次の窓に移る
            for (int i = m_screen->windows.size() - 1; i >= 0; --i) {
                QNeo9Window *o = m_screen->windows[i];
                if (o != this && o->m_visible && !o->m_nofocus) {
                    o->requestActivateWindow();
                    break;
                }
            }
        }
    }
}
void QNeo9Window::setWindowTitle(const QString &t)
{
    const QByteArray b = t.toUtf8();
    QByteArray old = m_title;                  // 画面のスレッドが読み終わるまで、前の文字を残す
    m_title = b;
    win->title = m_title.constData();
    if (m_opened)
        N9_Ctl(win, C_Title, 0);
}
void QNeo9Window::setWindowState(Qt::WindowStates s)
{
    if (!m_opened)
        return;
    const QRect a = screen()->availableGeometry();
    if (s & (Qt::WindowMaximized | Qt::WindowFullScreen)) {
        if (!m_normal.isValid())
            m_normal = geometry();
        setGeometry(s & Qt::WindowFullScreen ? a : a.marginsRemoved(frameMargins()));
        raise();
    } else if (m_normal.isValid()) {
        const QRect n = m_normal;
        m_normal = QRect();
        setGeometry(n);
    }
    QWindowSystemInterface::handleWindowStateChanged(window(), s & ~Qt::WindowMinimized);
}
void QNeo9Window::raise()
{
    m_screen->windows.removeAll(this);
    m_screen->windows.append(this);
    if (m_opened)
        N9_Ctl(win, C_Raise, 0);
}
void QNeo9Window::requestActivateWindow()
{
    if (m_nofocus || !m_opened)
        return;
    N9_Ctl(win, C_Raise, 1);
    QWindowSystemInterface::handleFocusWindowChanged(window(), Qt::ActiveWindowFocusReason);
}
void QNeo9Window::propagateSizeHints()
{
    if (m_opened)
        N9_Ctl(win, C_Resizable, windowMinimumSize() != windowMaximumSize() || windowMinimumSize().isEmpty());
}
// 描いた絵 (青緑赤の並び) を、画面用の並び (赤緑青) に直しながら写す
void QNeo9Window::show(const QImage &img, const QRegion &region, const QPoint &off)
{
    const QRect all = QRect(0, 0, win->w, win->h) & QRect(-off, img.size());
    for (const QRect &rr : region) {
        const QRect r = rr & all;
        if (r.isEmpty())
            continue;
        for (int y = r.top(); y <= r.bottom(); ++y) {
            const quint32 *s = reinterpret_cast<const quint32 *>(img.constScanLine(y + off.y())) + r.left() + off.x();
            quint32 *d = win->back + qsizetype(y) * win->w + r.left();
            int n = r.width();
            const v128_t a = wasm_i32x4_splat(int(0xff000000));
            for (; n >= 4; n -= 4, s += 4, d += 4)
                wasm_v128_store(d, wasm_v128_or(a, wasm_i8x16_shuffle(wasm_v128_load(s), a, 2, 1, 0, 3, 6, 5, 4, 7, 10, 9, 8, 11, 14, 13, 12, 15)));
            for (; n > 0; --n, ++s, ++d)
                *d = 0xff000000 | (*s & 0xff00) | (*s >> 16 & 255) | (*s & 255) << 16;
        }
    }
    __atomic_store_n(&win->dirty, 1, __ATOMIC_SEQ_CST);
    N9_ID();
}

// ----- 描く所 -----
void QNeo9BackingStore::resize(const QSize &size, const QRegion &)
{
    if (m_image.size() != size)
        m_image = QImage(size, window()->format().hasAlpha() ? QImage::Format_ARGB32_Premultiplied : QImage::Format_RGB32);
}
void QNeo9BackingStore::beginPaint(const QRegion &region)
{
    if (!m_image.hasAlphaChannel())
        return;
    for (const QRect &r : region & QRect(QPoint(), m_image.size()))
        for (int y = r.top(); y <= r.bottom(); ++y)
            memset(m_image.scanLine(y) + r.left() * 4, 0, r.width() * 4);
}
void QNeo9BackingStore::flush(QWindow *w, const QRegion &region, const QPoint &offset)
{
    // 中に作られた子の窓 (native な部品) は、いちばん上の窓に描く
    QPoint at;
    while (w->parent() && w->handle() != window()->handle()) {
        at += w->handle()->geometry().topLeft();
        w = w->parent();
    }
    if (auto *p = static_cast<QNeo9Window *>(w->handle()))
        p->show(m_image, region.translated(at), offset - at);
}
bool QNeo9BackingStore::scroll(const QRegion &area, int dx, int dy)
{
    if (area.rectCount() != 1)
        return false;
    const QRect a = area.boundingRect() & QRect(QPoint(), m_image.size()), t = a.translated(dx, dy) & a;
    if (t.isEmpty())
        return true;
    const QRect s = t.translated(-dx, -dy);
    const int n = t.width() * 4, bpl = int(m_image.bytesPerLine());
    uchar *b = m_image.bits();
    for (int i = 0; i < t.height(); ++i) {
        const int k = dy > 0 ? t.height() - 1 - i : i;
        memmove(b + qsizetype(t.top() + k) * bpl + t.left() * 4, b + qsizetype(s.top() + k) * bpl + s.left() * 4, n);
    }
    return true;
}

// ----- マウスの形 -----
void QNeo9Cursor::changeCursor(QCursor *c, QWindow *w)
{
    static const uchar M[] = { 1, 1, 4, 3, 2, 9, 8, 7, 6, 10, 0, 9, 8, 12, 11, 12, 12, 5, 1, 12, 1, 1 };  // Qt の番号 → win.js の CUR
    const int k = c ? int(c->shape()) : 0;
    if (auto *p = static_cast<QNeo9Window *>(w ? w->handle() : nullptr))
        N9_Ctl(p->win, C_Cursor, k == Qt::WhatsThisCursor ? 1 : k < int(sizeof M) ? M[k] : 1);
}

// ----- クリップボード -----
void QNeo9Clipboard::setMimeData(QMimeData *data, QClipboard::Mode mode)
{
    QPlatformClipboard::setMimeData(data, mode);
    if (mode == QClipboard::Clipboard && data && data->hasText()) {
        const QByteArray b = data->text().toUtf8();
        N9_Ctl(b.constData(), C_Clip, int(b.size()));
    }
}
void QNeo9Clipboard::fromPage(const QString &text)
{
    QMimeData *cur = mimeData(QClipboard::Clipboard);
    if (cur && cur->hasText() && QString(cur->text()).remove(u'\r') == QString(text).remove(u'\r'))
        return;                                // 自分でコピーしたものなら、書式つきのまま使う
    auto *d = new QMimeData;
    d->setText(text);
    QPlatformClipboard::setMimeData(d, QClipboard::Clipboard);
}

// ----- 文字の入力 (日本語も) ----- 変換はブラウザーがする。途中の文字と、決まった文字が届く
void QNeo9Input::update(Qt::InputMethodQueries q)
{
    if (!(q & (Qt::ImCursorRectangle | Qt::ImEnabled)) || !QGuiApplication::focusObject())
        return;
    QWindow *w = QGuiApplication::focusWindow();
    auto *p = static_cast<QNeo9Window *>(w ? w->handle() : nullptr);
    if (!p)
        return;
    const QRectF r = QGuiApplication::inputMethod()->cursorRectangle();
    const QPoint n = QHighDpi::toNativeLocalPosition(r.bottomLeft().toPoint(), w);
    N9_Ctl(p->win, C_Text, (qBound(0, n.x(), 32767)) | qBound(0, n.y(), 32767) << 16);
}
void QNeo9Input::preedit(const QString &t)
{
    QWindowSystemInterface::flushWindowSystemEvents();       // 先に打った文字を、先に届ける
    if (!QGuiApplication::focusObject() || (t.isEmpty() && !m_composing))
        return;
    m_composing = !t.isEmpty();
    QTextCharFormat f;
    f.setFontUnderline(true);
    QInputMethodEvent e(t, { QInputMethodEvent::Attribute(QInputMethodEvent::TextFormat, 0, int(t.size()), f), QInputMethodEvent::Attribute(QInputMethodEvent::Cursor, int(t.size()), 1) });
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &e);
}
void QNeo9Input::commit(const QString &t)
{
    QWindowSystemInterface::flushWindowSystemEvents();
    m_composing = false;
    if (!QGuiApplication::focusObject())
        return;
    QInputMethodEvent e;
    e.setCommitString(t);
    QCoreApplication::sendEvent(QGuiApplication::focusObject(), &e);
}

// ----- できごと -----
static QString mail()
{
    const int n = N9_Ctl(nullptr, C_Mail, 0);
    if (n <= 0)
        return QString();
    QByteArray b(n, Qt::Uninitialized);
    N9_Ctl(b.data(), C_Mail, n);
    return QString::fromUtf8(b);
}
static int qtKey(int k, int ch, int scan)
{
    static const int F[][2] = { { 8, Qt::Key_Backspace }, { 9, Qt::Key_Tab }, { 13, Qt::Key_Return }, { 16, Qt::Key_Shift }, { 17, Qt::Key_Control }, { 18, Qt::Key_Alt }, { 19, Qt::Key_Pause }, { 20, Qt::Key_CapsLock }, { 27, Qt::Key_Escape }, { 32, Qt::Key_Space }, { 33, Qt::Key_PageUp }, { 34, Qt::Key_PageDown }, { 35, Qt::Key_End }, { 36, Qt::Key_Home }, { 37, Qt::Key_Left }, { 38, Qt::Key_Up }, { 39, Qt::Key_Right }, { 40, Qt::Key_Down }, { 44, Qt::Key_Print }, { 45, Qt::Key_Insert }, { 46, Qt::Key_Delete }, { 91, Qt::Key_Meta }, { 92, Qt::Key_Meta }, { 93, Qt::Key_Menu }, { 144, Qt::Key_NumLock }, { 145, Qt::Key_ScrollLock } };
    if (scan == 88)
        return Qt::Key_Enter;
    for (const auto &f : F)
        if (f[0] == k)
            return f[1];
    if (k >= 112 && k <= 135)
        return Qt::Key_F1 + k - 112;
    if (ch > 32 && ch < 127)
        return ch >= 'a' && ch <= 'z' ? ch - 32 : ch;
    if ((k >= 'A' && k <= 'Z') || (k >= '0' && k <= '9'))
        return k;
    if (k >= 96 && k <= 105)
        return Qt::Key_0 + k - 96;
    static const int P[][2] = { { 45, Qt::Key_Minus }, { 46, Qt::Key_Equal }, { 47, Qt::Key_BracketLeft }, { 48, Qt::Key_BracketRight }, { 49, Qt::Key_Backslash }, { 51, Qt::Key_Semicolon }, { 52, Qt::Key_Apostrophe }, { 53, Qt::Key_QuoteLeft }, { 54, Qt::Key_Comma }, { 55, Qt::Key_Period }, { 56, Qt::Key_Slash }, { 84, Qt::Key_Slash }, { 85, Qt::Key_Asterisk }, { 86, Qt::Key_Minus }, { 87, Qt::Key_Plus }, { 99, Qt::Key_Period } };
    for (const auto &p : P)
        if (p[0] == scan)
            return p[1];
    return ch ? ch : Qt::Key_unknown;
}
// 修飾キーは、できごとの上の桁に入って届く (20: Shift 21: Ctrl 22: Alt 23: 有効)。ないときは今の状態を見る
static void readMods(const N9Win *w, int c)
{
    if (c > 0 && c >> 23 & 1) {
        g_mods = (c >> 20 & 1 ? Qt::ShiftModifier : Qt::NoModifier) | (c >> 21 & 1 ? Qt::ControlModifier : Qt::NoModifier) | (c >> 22 & 1 ? Qt::AltModifier : Qt::NoModifier);
        return;
    }
    auto on = [w](int k) { return (__atomic_load_n(&w->keys[k >> 5], __ATOMIC_RELAXED) >> (k & 31) & 1) != 0; };
    g_mods = (on(16) ? Qt::ShiftModifier : Qt::NoModifier) | (on(17) ? Qt::ControlModifier : Qt::NoModifier) | (on(18) ? Qt::AltModifier : Qt::NoModifier);
}
void QNeo9Dispatcher::key(QNeo9Window *w, const N9Event &e, bool down)
{
    QWindowSystemInterface::flushWindowSystemEvents();       // 近道のキーはすぐ届くので、先に打った文字を追い越さないようにする
    if (!QNeo9Integration::self->screen->windows.contains(w))
        return;
    readMods(w->win, e.c);
    const int scan = e.c >> 8 & 511, k = qtKey(e.a, down ? e.b : 0, scan);
    Qt::KeyboardModifiers m = g_mods;
    auto self = [&](int key, Qt::KeyboardModifier f) { if (k == key) m.setFlag(f, down); };   // 修飾キー自身
    self(Qt::Key_Shift, Qt::ShiftModifier);
    self(Qt::Key_Control, Qt::ControlModifier);
    self(Qt::Key_Alt, Qt::AltModifier);
    if (scan >= 84 && scan <= 99)
        m |= Qt::KeypadModifier;
    QString text;
    if (down) {
        if (m & Qt::ControlModifier && k >= Qt::Key_A && k <= Qt::Key_Z)
            text = QChar(k - 64);
        else if (e.b && k != Qt::Key_unknown)
            text = e.b == 27 || e.b == 8 || e.b == 9 || e.b == 13 ? QString(QChar(e.b)) : QString::fromUcs4(reinterpret_cast<const char32_t *>(&e.b), 1);
        else if (k == Qt::Key_Delete)
            text = QChar(127);
    }
    int kk = k;
    if (kk == Qt::Key_Tab && m & Qt::ShiftModifier)
        kk = Qt::Key_Backtab;
    QWindow *t = QGuiApplication::focusWindow() ? QGuiApplication::focusWindow() : w->window();
    if (down && QWindowSystemInterface::handleShortcutEvent(t, ulong(N9_Tick()), kk, m, scan, e.a, 0, text, e.c & 1))
        return;
    QWindowSystemInterface::handleExtendedKeyEvent(t, ulong(N9_Tick()), down ? QEvent::KeyPress : QEvent::KeyRelease, kk, m, scan, e.a, 0, text, e.c & 1);
}
void QNeo9Dispatcher::mouse(QNeo9Window *w, const N9Event &e)
{
    readMods(w->win, e.type == 7 ? 0 : e.c);
    const QPointF local(e.a, e.b), global = local + w->geometry().topLeft();
    QNeo9Integration::self->screen->m_cursor.at = global.toPoint();
    const ulong t = ulong(N9_Tick());
    if (e.type == 7) {                          // ホイール: 送る量 (点) が届く
        const int d = e.c;
        QWindowSystemInterface::handleWheelEvent(w->window(), t, local, global, QPoint(), g_mods & Qt::AltModifier ? QPoint(-d, 0) : QPoint(0, -d), g_mods);
        return;
    }
    auto btn = [](int c) { return c & 1 ? Qt::LeftButton : c & 2 ? Qt::RightButton : c & 4 ? Qt::MiddleButton : Qt::NoButton; };
    QEvent::Type ty = QEvent::MouseMove;
    Qt::MouseButton b = Qt::NoButton;
    if (e.type == 5) {
        b = btn(e.c);
        g_buttons |= b;
        ty = QEvent::MouseButtonPress;
        g_grab = w->window();
    } else if (e.type == 6) {
        b = btn(e.c);
        g_buttons &= ~Qt::MouseButtons(b);
        ty = QEvent::MouseButtonRelease;
    }
    if (g_under != w->window() && !g_buttons) {
        QWindowSystemInterface::handleEnterLeaveEvent(w->window(), g_under, local, global);
        g_under = w->window();
    }
    QWindowSystemInterface::handleMouseEvent(w->window(), t, local, global, g_buttons, b, ty, g_mods);
}
bool QNeo9Dispatcher::pump(QEventLoop::ProcessEventsFlags flags)
{
    static bool lost;                           // 近道のキーから箱が開くと、この中からもう一度呼ばれる。その間もできごとを読み続けられるようにしておく
    QNeo9Integration *I = QNeo9Integration::self;
    if (!I)
        return QWindowSystemInterface::sendWindowSystemEvents(flags);
    const QList<QNeo9Window *> all = I->screen->windows;
    for (QNeo9Window *w : all) {
        while (I->screen->windows.contains(w)) {
            N9Win *W = w->win;
            if (__atomic_load_n(&W->head, __ATOMIC_SEQ_CST) == W->tail)
                break;
            const N9Event e = W->ev[W->tail & 255];
            __atomic_store_n(&W->tail, W->tail + 1, __ATOMIC_SEQ_CST);
            switch (e.type) {
            case 1:
                key(w, e, true);
                break;
            case 2:
                key(w, e, false);
                break;
            case 3:
                if (e.b >= 32)
                    I->m_input->commit(QString::fromUcs4(reinterpret_cast<const char32_t *>(&e.b), 1));
                break;
            case 4: case 5: case 6: case 7:
                mouse(w, e);
                break;
            case 8:
                QWindowSystemInterface::handleCloseEvent(w->window());
                break;
            case 9: {                           // 角を引っぱった
                const QSize mn = w->windowMinimumSize(), mx = w->windowMaximumSize();
                QSize s = QSize(e.a, e.b).expandedTo(mn);
                if (!mx.isEmpty())
                    s = s.boundedTo(mx);
                w->setGeometry(QRect(w->geometry().topLeft(), s));
                break;
            }
            case 11:
                if (e.a) {
                    lost = false;
                    if (QGuiApplication::focusWindow() != w->window())
                        QWindowSystemInterface::handleFocusWindowChanged(w->window(), Qt::ActiveWindowFocusReason);
                    I->screen->windows.removeAll(w);
                    I->screen->windows.append(w);
                } else {
                    lost = true;
                }
                break;
            case 13:                            // 見出しを引っぱった
                if (w->geometry().topLeft() != QPoint(e.a, e.b)) {
                    const QRect r(QPoint(e.a, e.b), w->geometry().size());
                    w->QPlatformWindow::setGeometry(r);
                    W->x = e.a;
                    W->y = e.b;
                    QWindowSystemInterface::handleGeometryChange(w->window(), r);
                }
                break;
            case 14: {                          // 文字の束: 0 貼り付け 1 変換の途中 2 決まった文字
                const QString t = mail();
                if (e.c == 0)
                    I->m_clip.fromPage(t);
                else if (e.c == 1)
                    I->m_input->preedit(t);
                else
                    I->m_input->commit(t);
                break;
            }
            case 15:                            // □ のボタン
                if (w->window()->windowStates() & Qt::WindowMaximized)
                    w->window()->showNormal();
                else
                    w->window()->showMaximized();
                break;
            case 16:                            // ページの大きさが変わった
                I->screen->update();
                QWindowSystemInterface::handleScreenGeometryChange(I->screen->screen(), I->screen->geometry(), I->screen->availableGeometry());
                break;
            case 17:                            // マウスが出ていった
                if (g_under == w->window() && !g_buttons) {
                    QWindowSystemInterface::handleLeaveEvent(w->window());
                    g_under = nullptr;
                }
                break;
            }
        }
    }
    if (std::exchange(lost, false))
        QWindowSystemInterface::handleFocusWindowChanged(nullptr, Qt::ActiveWindowFocusReason);
    return QWindowSystemInterface::sendWindowSystemEvents(flags);
}

// ----- 書体と見た目 -----
QString QNeo9Fonts::fontDir() const { return QStringLiteral("/h0/PKG/qt/fonts"); }
void QNeo9Fonts::populateFontDatabase()
{
    for (const QString &d : { fontDir(), QStringLiteral("/h0/SYS/FONTS") }) {
        QDir dir(d);
        for (const QFileInfo &f : dir.entryInfoList({ u"*.ttf"_s, u"*.otf"_s, u"*.ttc"_s }, QDir::Files))
            addTTFile(QByteArray(), QFile::encodeName(f.absoluteFilePath()));
    }
}
QFont QNeo9Fonts::defaultFont() const { return QFont(QStringLiteral("M PLUS 1p"), 10); }
QStringList QNeo9Fonts::fallbacksForFamily(const QString &, QFont::Style, QFont::StyleHint, QChar::Script) const { return { QStringLiteral("M PLUS 1p"), QStringLiteral("DejaVu Sans") }; }
QNeo9Theme::QNeo9Theme() : m_font(QStringLiteral("M PLUS 1p"), 10), m_fixed(QStringLiteral("DejaVu Sans Mono"), 10)
{
    m_fixed.setStyleHint(QFont::Monospace);
    m_palette = QPalette(QColor(0xef, 0xec, 0xe4), QColor(0xef, 0xec, 0xe4));
    m_palette.setColor(QPalette::Base, QColor(0xff, 0xfe, 0xfb));
    m_palette.setColor(QPalette::AlternateBase, QColor(0xe9, 0xf2, 0xe8));
    m_palette.setColor(QPalette::Highlight, QColor(0xd0, 0x4a, 0x1c));
    m_palette.setColor(QPalette::HighlightedText, Qt::white);
    m_palette.setColor(QPalette::Accent, QColor(0xd0, 0x4a, 0x1c));
    m_palette.setColor(QPalette::Link, QColor(0x1f, 0x5f, 0xa8));
    m_palette.setColor(QPalette::ToolTipBase, QColor(0xff, 0xf8, 0xdc));
    m_palette.setColor(QPalette::ToolTipText, Qt::black);
}
QVariant QNeo9Theme::themeHint(ThemeHint h) const
{
    switch (h) {
    case StyleNames:
        return QStringList{ QStringLiteral("Fusion") };
    case DialogButtonBoxLayout:
        return 0;
    case UiEffects:
        return 0;
    default:
        return QPlatformTheme::themeHint(h);
    }
}
const QFont *QNeo9Theme::font(Font t) const { return t == FixedFont ? &m_fixed : t == SystemFont ? &m_font : nullptr; }
const QPalette *QNeo9Theme::palette(Palette t) const { return t == SystemPalette ? &m_palette : nullptr; }

// Qt の部品の言葉 (「保存」「ファイル名」など) を、ブラウザーの言語に合わせる
static void translate()
{
    auto *t = new QTranslator(QCoreApplication::instance());
    if (t->load(QLocale(), QStringLiteral("qtbase"), QStringLiteral("_"), QStringLiteral("/h0/PKG/qt/translations")))
        QCoreApplication::installTranslator(t);
    else
        delete t;
}
Q_COREAPP_STARTUP_FUNCTION(translate)

// ----- まとめ -----
QNeo9Integration::QNeo9Integration() { self = this; }
QNeo9Integration::~QNeo9Integration()
{
    if (screen)
        QWindowSystemInterface::handleScreenRemoved(screen);
    delete m_input;
    self = nullptr;
}
void QNeo9Integration::initialize()
{
    screen = new QNeo9Screen;
    QWindowSystemInterface::handleScreenAdded(screen);
    m_input = new QNeo9Input;
}
QPlatformWindow *QNeo9Integration::createPlatformWindow(QWindow *w) const { return new QNeo9Window(w, screen); }
bool QNeo9Integration::hasCapability(Capability cap) const
{
    switch (cap) {
    case ThreadedPixmaps:
    case OpenGL:
    case RasterGLSurface:
        return false;
    case MultipleWindows:
    case NonFullScreenWindows:
    case WindowManagement:
        return true;
    default:
        return QPlatformIntegration::hasCapability(cap);
    }
}
QVariant QNeo9Integration::styleHint(StyleHint h) const { return h == ShowIsFullScreen ? QVariant(false) : QPlatformIntegration::styleHint(h); }
Qt::KeyboardModifiers QNeo9Integration::queryKeyboardModifiers() const { return g_mods; }
void QNeo9Integration::beep() const {}
QT_END_NAMESPACE
