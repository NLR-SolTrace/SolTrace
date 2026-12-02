#include "documentation_module.h"
#include "support/qt_file_helpers.h"
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QFileInfoList>
#include <QStringList>

#define DOCS_DEBUG_INFO false

namespace SolTrace::GUI::App {

DocumentationModule::DocumentationModule(QObject* parent, Locale locale)
    : QObject(parent), m_directory_path(":/docs"), m_locale(locale) {
    connect(this,
            &DocumentationModule::locale_changed,
            this,
            &DocumentationModule::load);

    load();
}

void DocumentationModule::load() {
    if (m_docs.contains(m_locale)) return;

    if (!m_docs.contains(Locale::EN)) {
        doc_walker(Locale::EN, m_directory_path + "/" + locale_code(Locale::EN));
    }
    if (m_locale != Locale::EN) {
        doc_walker(m_locale, m_directory_path + "/" + locale_code(m_locale));
    }

    set_version(version() + 1);
}

void DocumentationModule::doc_walker(Locale locale,
                                     const QString& dir_path,
                                     const QString& key_prefix,
                                     int            depth) {
    QDir dir(dir_path);

    if (!dir.exists()) {
        if (DOCS_DEBUG_INFO)
            qDebug() << "Directory does not exist: " << dir_path;
        return;
    }

    QString dir_name = dir.dirName();

    // Process files in this directory
    QFileInfoList file_infos = dir.entryInfoList({ "*.json" }, QDir::Files);

    for (const QFileInfo& file_info : file_infos) {
        QFile file(file_info.canonicalFilePath());

        QString name = file_info.completeBaseName();

        QString new_key;

        if (depth == 0) {
            new_key = name;
        } else if (name == dir_name) {
            new_key = key_prefix;
        } else {
            new_key = key_prefix.isEmpty() ? name : key_prefix + "." + name;
        }

        m_docs[locale].insert(new_key,
                                Support::parse_processed_doc_file(file));
    }

    QFileInfoList subdirs =
        dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QFileInfo& subdir_info : subdirs) {
        QString name = subdir_info.fileName();
        QString new_prefix =
            key_prefix.isEmpty() ? name : key_prefix + "." + name;

        doc_walker(locale, subdir_info.absoluteFilePath(), new_prefix, depth + 1);
    }
}

QString DocumentationModule::get(QString key, QString metadata_key) {
    auto* result = find_document(key);

    if (result == nullptr) return "Error: invalid doc key " + key;

    if (metadata_key.isEmpty()) return result->body();

    return result->metadata(metadata_key);
}

QString DocumentationModule::blocks(QString key) {
    auto* result = find_document(key);

    if (result == nullptr) return "[]";

    return result->blocks_json();
}

Support::MarkdownDocument* DocumentationModule::find_document(
    const QString& key) const {
    const auto localized = m_docs.constFind(m_locale);
    if (localized != m_docs.cend()) {
        if (auto* doc = localized->value(key, nullptr)) return doc;
    }

    const auto english = m_docs.constFind(Locale::EN);
    return english == m_docs.cend() ? nullptr : english->value(key, nullptr);
}

QString DocumentationModule::locale_code(Locale locale) {
    switch (locale) {
    case Locale::EN: return QStringLiteral("en");
    case Locale::ES: return QStringLiteral("es");
    case Locale::DE: return QStringLiteral("de");
    }
    return QStringLiteral("en");
}

} // namespace SolTrace::GUI::App
