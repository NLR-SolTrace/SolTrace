#pragma once

#include "modules/documentation_module.h"

class QTranslator;

namespace SolTrace::GUI::App {

class AppData;

class AppSettings {
public:
    static DocumentationModule::Locale startup_locale();
    static void install_startup_translation(QTranslator& translator);
    static void save_language_preference(AppData const& app);
    static void load_session(AppData& app);
    static void save_session(AppData const& app);
    static void clear_session();
};

} // namespace SolTrace::GUI::App
