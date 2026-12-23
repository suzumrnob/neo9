// はじめての Qt。  qt /h0/PKG/qt/samples/hello.cpp; hello
#include <QtWidgets>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QWidget w;
    w.setWindowTitle("Qt on neo9");
    auto *label = new QLabel("こんにちは、Qt！");
    label->setAlignment(Qt::AlignCenter);
    QFont f = label->font();
    f.setPointSize(24);
    f.setBold(true);
    label->setFont(f);
    auto *name = new QLineEdit;
    name->setPlaceholderText("お名前 (日本語も入ります)");
    auto *button = new QPushButton("あいさつする");
    auto *count = new QSlider(Qt::Horizontal);
    count->setRange(1, 5);

    auto *box = new QVBoxLayout(&w);
    box->addWidget(label);
    box->addWidget(name);
    box->addWidget(count);
    box->addWidget(button);

    auto greet = [&] {
        QString who = name->text().isEmpty() ? "Qt" : name->text();
        label->setText("こんにちは、" + who + QString("！").repeated(count->value()));
    };
    QObject::connect(button, &QPushButton::clicked, greet);
    QObject::connect(name, &QLineEdit::returnPressed, greet);
    QObject::connect(count, &QSlider::valueChanged, greet);

    w.resize(420, 220);
    w.show();
    return app.exec();
}
