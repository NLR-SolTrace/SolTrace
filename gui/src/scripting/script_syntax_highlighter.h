#pragma once

#include <QPointer>
#include <QQuickTextDocument>
#include <QSyntaxHighlighter>
#include <qqmlintegration.h>

namespace SolTrace::GUI::Scripting {

/// JavaScript coloring for the script editor's plain-text document.
class ScriptSyntaxHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument* textDocument READ textDocument WRITE
                   setTextDocument NOTIFY textDocumentChanged)

public:
    explicit ScriptSyntaxHighlighter(QObject* parent = nullptr);

    QQuickTextDocument* textDocument() const;
    void                setTextDocument(QQuickTextDocument* document);

signals:
    void textDocumentChanged();

protected:
    void highlightBlock(QString const& text) override;

private:
    enum BlockState {
        Code,
        BlockComment,
        SingleQuoted,
        DoubleQuoted,
        Template
    };

    qsizetype highlight_span(QString const& text,
                             qsizetype      start,
                             qsizetype      content_start,
                             BlockState     state);

    QPointer<QQuickTextDocument> m_text_document;
};

} // namespace SolTrace::GUI::Scripting
