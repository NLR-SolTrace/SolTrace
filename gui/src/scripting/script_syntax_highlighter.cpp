#include "script_syntax_highlighter.h"

#include <QColor>
#include <QRegularExpression>
#include <QSet>

namespace SolTrace::GUI::Scripting {

namespace {

const QColor keyword_color(0xc8, 0xa5, 0xfa);
const QColor string_color(0xb5, 0xd9, 0x8d);
const QColor number_color(0xf2, 0xb6, 0x84);
const QColor comment_color(0x9b, 0xa4, 0xb4);
const QColor api_color(0x8f, 0xca, 0xf5);

} // namespace

ScriptSyntaxHighlighter::ScriptSyntaxHighlighter(QObject* parent)
    : QSyntaxHighlighter(parent) { }

QQuickTextDocument* ScriptSyntaxHighlighter::textDocument() const {
    return m_text_document;
}

void ScriptSyntaxHighlighter::setTextDocument(QQuickTextDocument* document) {
    if (m_text_document == document) return;
    if (m_text_document) disconnect(m_text_document, nullptr, this, nullptr);

    m_text_document = document;

    setDocument(document ? document->textDocument() : nullptr);

    if (document) {
        connect(document,
                &QQuickTextDocument::textDocumentChanged,
                this,
                [this] { setDocument(m_text_document->textDocument()); });
        connect(document, &QObject::destroyed, this, [this] {
            setDocument(nullptr);
            emit textDocumentChanged();
        });
    }
    emit textDocumentChanged();
}

qsizetype ScriptSyntaxHighlighter::highlight_span(QString const& text,
                                                  qsizetype      start,
                                                  qsizetype      content_start,
                                                  BlockState     state) {
    if (state == BlockComment) {
        const auto close = text.indexOf(QStringLiteral("*/"), content_start);
        const auto end   = close < 0 ? text.size() : close + 2;
        setFormat(static_cast<int>(start),
                  static_cast<int>(end - start),
                  comment_color);
        if (close < 0) setCurrentBlockState(state);
        return end;
    }

    const auto quote = state == Template       ? QLatin1Char('`')
                       : state == DoubleQuoted ? QLatin1Char('"')
                                               : QLatin1Char('\'');

    auto end       = content_start;
    bool closed    = false;
    bool continued = false;

    while (end < text.size()) {
        const auto character = text[end++];
        if (character == QLatin1Char('\\')) {
            if (end < text.size()) ++end;
            else
                continued = true;
        } else if (character == quote) {
            closed = true;
            break;
        }
    }

    setFormat(
        static_cast<int>(start), static_cast<int>(end - start), string_color);
    if (!closed && (state == Template || continued))
        setCurrentBlockState(state);
    return end;
}

void ScriptSyntaxHighlighter::highlightBlock(QString const& text) {
    // It's gross. But it works.

    static const QRegularExpression token(QStringLiteral(
        R"js(//|/\*|['"`]|(?<number>0[xX][\da-fA-F_]+n?|0[bB][01_]+n?|0[oO][0-7_]+n?|(?:\d[\d_]*(?:\.\d[\d_]*)?|\.\d[\d_]*)(?:[eE][+-]?\d[\d_]*)?n?)|[$_\p{L}][$_\p{L}\p{M}\p{N}]*)js"));

    static const auto keywords = [] {
        const auto words =
            QStringLiteral(
                "as async await break case catch class const continue debugger "
                "default "
                "delete do else export extends false finally for from function "
                "if import "
                "in instanceof let new null of return static super switch this "
                "throw "
                "true try typeof undefined var void while with yield")
                .split(QLatin1Char(' '));

        return QSet<QString>(words.begin(), words.end());
    }();

    static const QSet<QString> api_names {
        QStringLiteral("db"),      QStringLiteral("refs"),
        QStringLiteral("scenes"),  QStringLiteral("sim"),
        QStringLiteral("console"),
    };

    setCurrentBlockState(Code);

    qsizetype offset = 0;

    if (previousBlockState() > Code) {
        offset = highlight_span(
            text, 0, 0, static_cast<BlockState>(previousBlockState()));
    }

    while (offset < text.size()) {
        const auto match = token.match(text, offset);
        if (!match.hasMatch()) break;

        const auto word     = match.captured();
        const auto start    = match.capturedStart();
        offset              = match.capturedEnd();
        const auto length   = static_cast<int>(offset - start);
        const auto position = static_cast<int>(start);
        if (word == QStringLiteral("//")) {
            setFormat(
                position, static_cast<int>(text.size() - start), comment_color);
            break;
        }
        if (word == QStringLiteral("/*")) {
            offset = highlight_span(text, start, offset, BlockComment);
        } else if (word == QStringLiteral("'")) {
            offset = highlight_span(text, start, offset, SingleQuoted);
        } else if (word == QStringLiteral("\"")) {
            offset = highlight_span(text, start, offset, DoubleQuoted);
        } else if (word == QStringLiteral("`")) {
            offset = highlight_span(text, start, offset, Template);
        } else if (match.capturedStart(QStringLiteral("number")) >= 0) {
            setFormat(position, length, number_color);
        } else if (keywords.contains(word)) {
            setFormat(position, length, keyword_color);
        } else if (api_names.contains(word)) {
            setFormat(position, length, api_color);
        }
    }
}

} // namespace SolTrace::GUI::Scripting
