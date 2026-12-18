#pragma once

#include <QJsonObject>
#include <QObject>

#ifndef Q_OS_WASM
#    include <QLocalServer>
#    include <QTemporaryDir>
#endif

namespace SolTrace::GUI::Scripting {

class Script;

/// Local JSON-RPC 2.0 transport for the script API. All calls run on the GUI
/// thread, using the same implementation as JavaScript.
class ApiRpcServer : public QObject {
    Q_OBJECT

    Script* m_script;
    bool    m_writable = false;
    QString m_token;
#ifndef Q_OS_WASM
    QTemporaryDir m_directory;
    QLocalServer  m_server;
    void          accept_connections();
#endif

public:
    explicit ApiRpcServer(Script*);
    QString start(bool writable);
    void    stop();

    static QJsonObject execute(Script*, QJsonObject request, bool writable);
};

} // namespace SolTrace::GUI::Scripting
