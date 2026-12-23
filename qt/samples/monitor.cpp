// neo9 の中を見る: いま動いているプロセスとモジュールの表。  qt /h0/PKG/qt/samples/monitor.cpp; monitor
// OS-9 のシステムコール (F$GPrDsc、F$GModDr) を、Qt の部品で表示する。行を選んで「止める」で kill
#include <QtWidgets>
#include <os9.h>
#undef major

struct Proc { int state, ppid, mod, wait, prio; double t0; int calls; QString name; };

class Graph : public QWidget
{
public:
    QList<double> v;
    void add(double x) { v.append(x); if (v.size() > 120) v.removeFirst(); update(); }
    QSize sizeHint() const override { return { 400, 90 }; }
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor(0x12, 0x18, 0x2b));
        p.setPen(QColor(255, 255, 255, 30));
        for (int i = 1; i < 4; i++) p.drawLine(0, height() * i / 4, width(), height() * i / 4);
        double top = 10;
        for (double x : v) top = qMax(top, x * 1.15);
        QPainterPath path;
        for (int i = 0; i < v.size(); i++) {
            QPointF q(width() * i / 119.0, height() - v[i] / top * height());
            i ? path.lineTo(q) : path.moveTo(q);
        }
        p.setPen(QPen(QColor(0xff, 0x7a, 0x45), 2));
        p.drawPath(path);
        p.setPen(Qt::white);
        p.drawText(rect().adjusted(8, 4, -8, -4), Qt::AlignTop | Qt::AlignLeft, QString("読み書き %1 回/秒").arg(v.isEmpty() ? 0 : v.last(), 0, 'f', 0));
    }
};

class Monitor : public QWidget
{
    Q_OBJECT
public:
    Monitor()
    {
        setWindowTitle("neo9 モニター");
        auto *box = new QVBoxLayout(this);
        box->addWidget(graph = new Graph);
        auto *tabs = new QTabWidget;
        procs = table({ "番号", "名前", "親", "優先度", "状態", "経過", "呼び出し" });
        mods = table({ "名前", "型", "版", "大きさ", "使用" });
        tabs->addTab(procs, "プロセス");
        tabs->addTab(mods, "モジュール");
        box->addWidget(tabs, 1);
        auto *row = new QHBoxLayout;
        row->addWidget(info = new QLabel, 1);
        auto *stop = new QPushButton("止める");
        row->addWidget(stop);
        box->addLayout(row);
        connect(stop, &QPushButton::clicked, this, &Monitor::stopSelected);
        connect(&timer, &QTimer::timeout, this, &Monitor::refresh);
        timer.start(500);
        refresh();
        resize(620, 460);
    }
private slots:
    void refresh()
    {
        char b[600];
        long long calls = 0;
        QList<QStringList> rows;
        for (int i = 1; i < 64; i++) {
            if (F_GPrDsc(i, b) < 0) continue;
            int *v = (int *)b;
            if (!v[0]) continue;
            double t0 = *(double *)(b + 64), s = (F_Time() - t0) / 1000;
            calls += (unsigned)v[22];
            rows.append({ QString::number(i), QString::fromUtf8(b + 92), QString::number(v[1]), QString::number(v[8]), v[4] ? "待ち" : "実行", s < 60 ? QString("%1 秒").arg(s, 0, 'f', 1) : QString("%1 分").arg(s / 60, 0, 'f', 1), QString::number((unsigned)v[22]) });
        }
        fill(procs, rows);
        if (last) graph->add(qMax(0LL, calls - last) * 2.0);
        last = calls;
        info->setText(QString("プロセス %1 個").arg(rows.size()));
        rows.clear();
        static char m[256 * 68];
        int n = F_GModDr(m, sizeof m);
        for (int i = 0; i < n && i < 256; i++) {
            int *v = (int *)(m + i * 68);
            rows.append({ QString::fromUtf8(m + i * 68 + 36), v[4] == 0x21 ? "副プログラム" : "プログラム", QString::number(v[6]), QLocale().toString(v[2]), QString::number(v[3]) });
        }
        fill(mods, rows);
    }
    void stopSelected()
    {
        int r = procs->currentRow();
        if (r < 0) return;
        int id = procs->item(r, 0)->text().toInt();
        if (QMessageBox::question(this, "止める", procs->item(r, 1)->text() + " を止めますか？") == QMessageBox::Yes) F_Send(id, 0);
    }
private:
    static QTableWidget *table(const QStringList &head)
    {
        auto *t = new QTableWidget(0, head.size());
        t->setHorizontalHeaderLabels(head);
        t->verticalHeader()->hide();
        t->setSelectionBehavior(QTableView::SelectRows);
        t->setEditTriggers(QTableView::NoEditTriggers);
        t->setAlternatingRowColors(true);
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        return t;
    }
    static void fill(QTableWidget *t, const QList<QStringList> &rows)
    {
        t->setRowCount(rows.size());
        for (int r = 0; r < rows.size(); r++)
            for (int c = 0; c < rows[r].size(); c++) {
                QTableWidgetItem *i = t->item(r, c);
                if (!i) t->setItem(r, c, i = new QTableWidgetItem);
                if (i->text() != rows[r][c]) i->setText(rows[r][c]);
            }
    }
    Graph *graph;
    QTableWidget *procs, *mods;
    QLabel *info;
    QTimer timer;
    long long last = 0;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Monitor m;
    m.show();
    return app.exec();
}
#include "monitor.moc"
