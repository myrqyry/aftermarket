#pragma once
#include <QPushButton>

namespace augment {
// Single-glyph actions must be at least as wide as they are tall.
// Qt drops a theme's cap radius if it exceeds either painted dimension.
// Preserve all native theme styling and recalculate through size hints
// when the theme, font or density changes.
class CompactActionButton final : public QPushButton {
public:
    explicit CompactActionButton(const QString &text,QWidget *parent=nullptr)
        :QPushButton(text,parent){}
    QSize sizeHint() const override {
        auto size=QPushButton::sizeHint();
        size.setWidth(qMax(size.width(),size.height()));
        return size;
    }
    QSize minimumSizeHint() const override {
        auto size=QPushButton::minimumSizeHint();
        size.setWidth(qMax(size.width(),sizeHint().height()));
        return size;
    }
};
}
