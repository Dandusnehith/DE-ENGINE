#pragma once
#include "studio.h"
namespace studio {
class Code : public QPlainTextEdit {
    QWidget* gutter;
    QCompleter* completion;
    void keyPressEvent(QKeyEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    bool eventFilter(QObject*, QEvent*) override;

  public:
    explicit Code(QString script);
    void findText(bool replace);
};
} // namespace studio
