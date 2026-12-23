// メモ帳。開く、保存、元に戻す、文字の飾り、検索つき。  qt /h0/PKG/qt/samples/memo.cpp; memo [ファイル]
#include <QtWidgets>

class Memo : public QMainWindow
{
    Q_OBJECT
public:
    Memo()
    {
        setCentralWidget(edit = new QTextEdit);
        edit->setAcceptRichText(true);
        QMenu *file = menuBar()->addMenu("ファイル(&F)");
        file->addAction("新しく作る", QKeySequence::New, this, [this] { if (keep()) { edit->clear(); setName({}); } });
        file->addAction("開く...", QKeySequence::Open, this, [this] {
            if (!keep()) return;
            QString n = QFileDialog::getOpenFileName(this, "開く", "/h0/USER", "文書 (*.txt *.md *.html *.c *.cpp *.b09 *.pas);;すべて (*)");
            if (!n.isEmpty()) load(n);
        });
        file->addAction("保存", QKeySequence::Save, this, &Memo::save);
        file->addAction("名前を付けて保存...", this, [this] { QString o = name; name.clear(); if (!save()) name = o; });
        file->addSeparator();
        file->addAction("終わる", QKeySequence("Ctrl+Q"), this, &QWidget::close);

        QMenu *e = menuBar()->addMenu("編集(&E)");
        e->addAction("元に戻す", QKeySequence::Undo, edit, &QTextEdit::undo);
        e->addAction("やり直す", QKeySequence::Redo, edit, &QTextEdit::redo);
        e->addSeparator();
        e->addAction("切り取り", QKeySequence::Cut, edit, &QTextEdit::cut);
        e->addAction("コピー", QKeySequence::Copy, edit, &QTextEdit::copy);
        e->addAction("貼り付け", QKeySequence::Paste, edit, &QTextEdit::paste);
        e->addSeparator();
        e->addAction("さがす...", QKeySequence("Ctrl+F"), this, [this] {
            bool ok;
            word = QInputDialog::getText(this, "さがす", "言葉:", QLineEdit::Normal, word, &ok);
            if (ok && !word.isEmpty() && !edit->find(word)) { edit->moveCursor(QTextCursor::Start); if (!edit->find(word)) statusBar()->showMessage("見つかりません", 3000); }
        });

        QToolBar *t = addToolBar("書式");
        auto style = [&](const QString &label, auto set) {
            QAction *a = t->addAction(label);
            a->setCheckable(true);
            connect(a, &QAction::toggled, this, [this, set](bool on) { QTextCharFormat f; set(f, on); edit->mergeCurrentCharFormat(f); edit->setFocus(); });
            return a;
        };
        style("太字", [](QTextCharFormat &f, bool on) { f.setFontWeight(on ? QFont::Bold : QFont::Normal); })->setShortcut(QKeySequence::Bold);
        style("斜体", [](QTextCharFormat &f, bool on) { f.setFontItalic(on); })->setShortcut(QKeySequence::Italic);
        style("下線", [](QTextCharFormat &f, bool on) { f.setFontUnderline(on); })->setShortcut(QKeySequence::Underline);
        t->addAction("色", this, [this] { QColor c = QColorDialog::getColor(edit->textColor(), this); if (c.isValid()) edit->setTextColor(c); });
        auto *size = new QSpinBox;
        size->setRange(6, 72);
        size->setValue(12);
        size->setSuffix(" pt");
        t->addWidget(size);
        connect(size, &QSpinBox::valueChanged, this, [this](int n) { edit->setFontPointSize(n); });
        edit->setFontPointSize(12);

        connect(edit, &QTextEdit::textChanged, this, [this] { statusBar()->showMessage(QString("%1 文字").arg(edit->toPlainText().size())); });
        connect(edit->document(), &QTextDocument::modificationChanged, this, &QWidget::setWindowModified);
        setName({});
        resize(620, 440);
    }
    void load(const QString &n)
    {
        QFile f(n);
        if (!f.open(QFile::ReadOnly)) { QMessageBox::warning(this, "メモ帳", n + " を開けません"); return; }
        QString s = QString::fromUtf8(f.readAll());
        if (n.endsWith(".html")) edit->setHtml(s); else edit->setPlainText(s);
        setName(n);
    }
protected:
    void closeEvent(QCloseEvent *e) override { if (keep()) e->accept(); else e->ignore(); }
private:
    bool save()
    {
        QString n = name.isEmpty() ? QFileDialog::getSaveFileName(this, "保存", "/h0/USER/memo.txt") : name;
        if (n.isEmpty()) return false;
        QFile f(n);
        if (!f.open(QFile::WriteOnly)) { QMessageBox::warning(this, "メモ帳", n + " に書けません"); return false; }
        f.write((n.endsWith(".html") ? edit->toHtml() : edit->toPlainText()).toUtf8());
        setName(n);
        return true;
    }
    bool keep()
    {
        if (!edit->document()->isModified()) return true;
        auto r = QMessageBox::question(this, "メモ帳", "変えたところを保存しますか？", QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        return r == QMessageBox::Save ? save() : r == QMessageBox::Discard;
    }
    void setName(const QString &n) { name = n; edit->document()->setModified(false); setWindowTitle((n.isEmpty() ? "名前なし" : QFileInfo(n).fileName()) + "[*] - メモ帳"); }
    QTextEdit *edit;
    QString name, word;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Memo m;
    if (argc > 1) m.load(argv[1]);
    m.show();
    return app.exec();
}
#include "memo.moc"
