#pragma once

#include <QObject>
#include <QPoint>
#include <QQuickTextDocument>
#include <qqmlintegration.h>

namespace SolTrace::GUI::Scripting {

/// Edit indentation in a script document while retaining the selection and undo
/// history.
class ScriptIndentation : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int tabWidth READ tabWidth CONSTANT)

public:
    explicit ScriptIndentation(QObject* parent = nullptr) : QObject(parent) { }

    int tabWidth() const { return 4; }

    /// Returns the updated selection anchor and cursor position.
    Q_INVOKABLE QPoint change(QQuickTextDocument* document,
                              int                 anchor,
                              int                 position,
                              bool                unindent) const;
};

} // namespace SolTrace::GUI::Scripting
