#include "script_indentation.h"

#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <algorithm>

namespace SolTrace::GUI::Scripting {

QPoint ScriptIndentation::change(QQuickTextDocument* document,
                                 int                 anchor,
                                 int                 position,
                                 bool                unindent) const {
    if (!document || !document->textDocument()) return { anchor, position };
    auto*     text   = document->textDocument();
    const int length = text->characterCount() - 1;
    anchor           = std::clamp(anchor, 0, length);
    position         = std::clamp(position, 0, length);

    QTextCursor selection(text);
    selection.setPosition(anchor);
    selection.setPosition(position, QTextCursor::KeepAnchor);
    const int width = tabWidth();

    if (!selection.hasSelection() && !unindent) {
        const auto block  = selection.block();
        const auto before = block.text().left(position - block.position());
        int        column = 0;
        for (const auto character : before)
            column +=
                character == QLatin1Char('\t') ? width - column % width : 1;
        selection.insertText(QString(width - column % width, QLatin1Char(' ')));
        return { selection.anchor(), selection.position() };
    }

    const int start = text->findBlock(selection.selectionStart()).position();
    // A selection ending at the beginning of a line leaves that line alone.
    auto block = text->findBlock(
        selection.hasSelection() ? selection.selectionEnd() - 1 : position);

    // Edit from the bottom upward so that the remaining block offsets stay
    // valid. Treat the whole operation as one undo step.
    QTextCursor edit(text);
    edit.beginEditBlock();
    for (; block.isValid() && block.position() >= start;
         block = block.previous()) {
        edit.setPosition(block.position());
        if (unindent) {
            int        count = 0;
            const auto line  = block.text();
            while (count < width && count < line.size()) {
                const auto character = line[count];
                if (character == QLatin1Char('\t')) {
                    ++count;
                    break;
                }
                if (character != QLatin1Char(' ')) break;
                ++count;
            }
            if (count) {
                edit.setPosition(block.position() + count,
                                 QTextCursor::KeepAnchor);
                edit.removeSelectedText();
            }
        } else {
            edit.insertText(QString(width, QLatin1Char(' ')));
        }
    }
    edit.endEditBlock();
    return { selection.anchor(), selection.position() };
}

} // namespace SolTrace::GUI::Scripting
