#include "code.h"
namespace studio {
class Syntax : public QSyntaxHighlighter {
    void highlightBlock(const QString& text) override {
        static const QRegularExpression token(
            R"rx(--.*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\b(?:function|end|local|if|then|else|elseif|for|in|do|return|while|repeat|until|break|nil|true|false|and|or|not)\b|\b\d+(?:\.\d+)?\b|\b\w+(?=\())rx");
        auto it = token.globalMatch(text);
        while (it.hasNext()) {
            auto m = it.next();
            auto s = m.captured();
            QColor c = s.startsWith("--")                    ? "#8197a5"
                       : s[0] == '\"' || s[0] == '\''        ? "#eac278"
                       : s[0].isDigit()                      ? "#ff9784"
                       : text.mid(m.capturedEnd(), 1) == "(" ? "#70dbbf"
                                                             : "#b6a1ff";
            setFormat(m.capturedStart(), m.capturedLength(), c);
        }
    }

  public:
    using QSyntaxHighlighter::QSyntaxHighlighter;
};
Code::Code(QString script) {
    setFont(QFont("Cascadia Mono", 11));
    setLineWrapMode(NoWrap);
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);
    setViewportMargins(48, 0, 0, 0);
    setPlainText(script);
    new Syntax(document());
    gutter = new QWidget(this);
    gutter->installEventFilter(this);
    connect(this, &Code::updateRequest, this, [this] { gutter->update(); });
    completion = new QCompleter(QStringList{"OnCreate",
                                            "OnUpdate",
                                            "OnCollisionEnter",
                                            "OnTriggerEnter",
                                            "OnClick",
                                            "Vector2",
                                            "Input",
                                            "is_pressed",
                                            "tapped",
                                            "Draw",
                                            "image",
                                            "text",
                                            "box",
                                            "strip",
                                            "oval",
                                            "sound",
                                            "mute",
                                            "exists",
                                            "transform",
                                            "position",
                                            "rotation",
                                            "velocity",
                                            "grounded",
                                            "otherTag",
                                            "playSound",
                                            "burst",
                                            "score",
                                            "destroy",
                                            "Flow",
                                            "function",
                                            "local",
                                            "return",
                                            "then",
                                            "else",
                                            "end"},
                                this);
    completion->setWidget(this);
    completion->setCompletionMode(QCompleter::PopupCompletion);
    completion->setCaseSensitivity(Qt::CaseInsensitive);
    connect(completion, qOverload<const QString&>(&QCompleter::activated), this, [this](QString s) {
        auto c = textCursor();
        c.select(QTextCursor::WordUnderCursor);
        c.insertText(s);
        setTextCursor(c);
    });
}
void Code::resizeEvent(QResizeEvent* e) {
    QPlainTextEdit::resizeEvent(e);
    gutter->setGeometry(1, 1, 43, height() - 2);
}
bool Code::eventFilter(QObject* obj, QEvent* e) {
    if (obj != gutter || e->type() != QEvent::Paint)
        return QPlainTextEdit::eventFilter(obj, e);
    QPainter p(gutter);
    p.setPen(QColor("#8090a3"));
    auto b = firstVisibleBlock();
    while (b.isValid()) {
        int y = blockBoundingGeometry(b).translated(contentOffset()).top() + viewport()->y() - 1;
        if (y > height())
            break;
        p.drawText(0, y, 38, fontMetrics().height(), Qt::AlignRight, QString::number(b.blockNumber() + 1));
        b = b.next();
    }
    return true;
}
void Code::keyPressEvent(QKeyEvent* ev) {
    if (completion->popup()->isVisible() &&
        (ev->key() == Qt::Key_Return || ev->key() == Qt::Key_Tab || ev->key() == Qt::Key_Escape)) {
        ev->ignore();
        return;
    }
    bool request = ev->key() == Qt::Key_Space && ev->modifiers().testFlag(Qt::ControlModifier);
    if (!request)
        QPlainTextEdit::keyPressEvent(ev);
    auto c = textCursor();
    c.select(QTextCursor::WordUnderCursor);
    if (request ||
        (!ev->text().isEmpty() && c.selectedText().size() >= 3 && ev->text().front().isLetter())) {
        completion->setCompletionPrefix(c.selectedText());
        auto r = cursorRect();
        r.setWidth(220);
        completion->complete(r);
    } else
        completion->popup()->hide();
}
void Code::findText(bool replace) {
    auto term = QInputDialog::getText(this, "DE Code Studio", "Find");
    if (term.isEmpty())
        return;
    if (replace) {
        bool ok = false;
        auto text = QInputDialog::getText(this, "Replace all", "Replacement", QLineEdit::Normal, "", &ok);
        if (ok) {
            auto c = textCursor();
            c.select(QTextCursor::Document);
            c.insertText(toPlainText().replace(term, text));
        }
    } else if (!find(term)) {
        moveCursor(QTextCursor::Start);
        find(term);
    }
}
} // namespace studio
