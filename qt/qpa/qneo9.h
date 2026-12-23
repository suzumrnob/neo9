// neo9 用の Qt の画面係 (QPA): 窓・描いた絵・マウス・キー・日本語入力・クリップボード・書体を、neo9 の窓につなぐ
#ifndef QNEO9_H
#define QNEO9_H
#include <QtCore/private/qeventdispatcher_neo9_p.h>
#include <QtGui/private/qfreetypefontdatabase_p.h>
#include <QtGui/private/qgenericunixthemes_p.h>
#include <qpa/qplatformbackingstore.h>
#include <qpa/qplatformclipboard.h>
#include <qpa/qplatformcursor.h>
#include <qpa/qplatforminputcontext.h>
#include <qpa/qplatformintegration.h>
#include <qpa/qplatformintegrationplugin.h>
#include <qpa/qplatformscreen.h>
#include <qpa/qplatformservices.h>
#include <qpa/qplatformtheme.h>
#include <qpa/qplatformwindow.h>
#include <qpa/qwindowsysteminterface.h>
#include <QtCore/qpointer.h>
#include <QtCore/qmimedata.h>
#include <QtGui/qimage.h>
QT_BEGIN_NAMESPACE
struct N9Event { int type, a, b, c; };
// 画面のスレッドと分け合う場所 (mods/gfx.c の W と同じ並び。ver 3 は、場所と飾りもこちらで決める窓)
struct N9Win {
    int ver, w, h, mode, dirty;
    quint32 *back, *buf[3];
    int ready, frame, closed, mx, my, mb, head, tail, keepopen;
    const char *title;
    quint32 hit[8];
    int *wake;
    int x, y, flags, rsv;
    quint32 keys[8];
    N9Event ev[256];
};
enum { N9_Frameless = 1, N9_Hidden = 2, N9_Top = 4, N9_NoFocus = 8 };
class QNeo9Screen;
class QNeo9Window : public QPlatformWindow
{
public:
    explicit QNeo9Window(QWindow *w, QNeo9Screen *s);
    ~QNeo9Window() override;
    void setGeometry(const QRect &r) override;
    void setVisible(bool on) override;
    void setWindowTitle(const QString &t) override;
    void setWindowFlags(Qt::WindowFlags f) override;
    void setWindowState(Qt::WindowStates s) override;
    QMargins frameMargins() const override;
    QRect normalGeometry() const override { return m_normal.isValid() ? m_normal : geometry(); }
    void raise() override;
    void requestActivateWindow() override;
    void propagateSizeHints() override;
    bool setKeyboardGrabEnabled(bool) override { return true; }
    bool setMouseGrabEnabled(bool) override { return true; }
    WId winId() const override { return m_id; }
    void show(const QImage &img, const QRegion &region, const QPoint &offset);
    void apply();                              // 場所、大きさ、飾りを画面に伝える
    void buffers();
    int flagsNow() const;
    N9Win *win = nullptr;
private:
    QNeo9Screen *m_screen;
    QByteArray m_title;
    QRect m_normal;
    WId m_id;
    bool m_frameless = false, m_popup = false, m_nofocus = false, m_opened = false, m_visible = false;
};
class QNeo9BackingStore : public QPlatformBackingStore
{
public:
    using QPlatformBackingStore::QPlatformBackingStore;
    QPaintDevice *paintDevice() override { return &m_image; }
    void beginPaint(const QRegion &region) override;
    void flush(QWindow *w, const QRegion &region, const QPoint &offset) override;
    void resize(const QSize &size, const QRegion &) override;
    bool scroll(const QRegion &area, int dx, int dy) override;
    QImage toImage() const override { return m_image; }
private:
    QImage m_image;
};
class QNeo9Cursor : public QPlatformCursor
{
public:
    void changeCursor(QCursor *c, QWindow *w) override;
    QPoint pos() const override { return at; }
    QPoint at;
};
class QNeo9Screen : public QPlatformScreen
{
public:
    QNeo9Screen();
    void update();
    QRect geometry() const override { return m_rect; }
    int depth() const override { return 32; }
    QImage::Format format() const override { return QImage::Format_RGB32; }
    QDpi logicalBaseDpi() const override { return QDpi(96, 96); }
    QDpi logicalDpi() const override { return QDpi(96 * dpr, 96 * dpr); }
    QSizeF physicalSize() const override { return QSizeF(m_rect.size()) / dpr * 25.4 / 96; }
    QPlatformCursor *cursor() const override { return const_cast<QNeo9Cursor *>(&m_cursor); }
    SubpixelAntialiasingType subpixelAntialiasingTypeHint() const override { return Subpixel_None; }
    QWindow *topLevelAt(const QPoint &p) const override;
    QString name() const override { return QStringLiteral("neo9"); }
    QList<QNeo9Window *> windows;              // 手前にあるものほど後ろ
    QNeo9Cursor m_cursor;
    qreal dpr = 1;
private:
    QRect m_rect;
};
class QNeo9Clipboard : public QPlatformClipboard
{
public:
    void setMimeData(QMimeData *data, QClipboard::Mode mode) override;
    void fromPage(const QString &text);        // ほかのアプリでコピーした文字が、貼り付けで届いた
};
class QNeo9Input : public QPlatformInputContext
{
    Q_OBJECT
public:
    bool isValid() const override { return true; }
    void update(Qt::InputMethodQueries q) override;
    void preedit(const QString &t);
    void commit(const QString &t);
    using QPlatformInputContext::commit;
private:
    bool m_composing = false;
};
class QNeo9Dispatcher : public QEventDispatcherNeo9
{
    Q_OBJECT
public:
    using QEventDispatcherNeo9::QEventDispatcherNeo9;
protected:
    bool pump(QEventLoop::ProcessEventsFlags flags) override;
private:
    void key(QNeo9Window *w, const N9Event &e, bool down);
    void mouse(QNeo9Window *w, const N9Event &e);
};
class QNeo9Fonts : public QFreeTypeFontDatabase
{
public:
    QString fontDir() const override;
    void populateFontDatabase() override;
    QFont defaultFont() const override;
    QStringList fallbacksForFamily(const QString &family, QFont::Style style, QFont::StyleHint hint, QChar::Script script) const override;
    bool fontsAlwaysScalable() const override { return true; }
};
class QNeo9Theme : public QPlatformTheme
{
public:
    QNeo9Theme();
    QVariant themeHint(ThemeHint hint) const override;
    const QFont *font(Font type) const override;
    const QPalette *palette(Palette type) const override;
private:
    QFont m_font, m_fixed;
    QPalette m_palette;
};
class QNeo9Integration : public QPlatformIntegration
{
public:
    QNeo9Integration();
    ~QNeo9Integration() override;
    static QNeo9Integration *self;
    bool hasCapability(Capability cap) const override;
    void initialize() override;
    QPlatformWindow *createPlatformWindow(QWindow *w) const override;
    QPlatformBackingStore *createPlatformBackingStore(QWindow *w) const override { return new QNeo9BackingStore(w); }
    QAbstractEventDispatcher *createEventDispatcher() const override { return new QNeo9Dispatcher; }
    QPlatformFontDatabase *fontDatabase() const override { return const_cast<QNeo9Fonts *>(&m_fonts); }
    QPlatformClipboard *clipboard() const override { return const_cast<QNeo9Clipboard *>(&m_clip); }
    QPlatformInputContext *inputContext() const override { return m_input; }
    QStringList themeNames() const override { return { QStringLiteral("neo9") }; }
    QPlatformTheme *createPlatformTheme(const QString &) const override { return new QNeo9Theme; }
    QVariant styleHint(StyleHint hint) const override;
    Qt::KeyboardModifiers queryKeyboardModifiers() const override;
    void beep() const override;
    QNeo9Screen *screen = nullptr;
    QNeo9Clipboard m_clip;
    QNeo9Input *m_input = nullptr;
private:
    QNeo9Fonts m_fonts;
};
class QNeo9IntegrationPlugin : public QPlatformIntegrationPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QPlatformIntegrationFactoryInterface_iid FILE "neo9.json")
public:
    QPlatformIntegration *create(const QString &, const QStringList &) override { return new QNeo9Integration; }
};
QT_END_NAMESPACE
#endif
