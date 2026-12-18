#pragma once

#include <QJsonObject>
#include <QString>
#include <QVariantList>

namespace SolTrace::GUI::Scripting {

class ScriptDBInterface;

class SchemaBuilder {
public:
    static QJsonObject  build(ScriptDBInterface*, QString task);
    static QString      build_markdown(ScriptDBInterface*, QString task = { });
    static QVariantList build_reference(ScriptDBInterface*);
};

} // namespace SolTrace::GUI::Scripting
