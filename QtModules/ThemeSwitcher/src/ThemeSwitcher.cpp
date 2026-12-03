#include "ThemeSwitcher.h"
#include "GeneralConfig.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVariantMap>
#include <QUrl>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <LayerShellQt/Window>

QString ThemeSwitcher::config_path() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + "/ahoiplank/config.json";
}

QString ThemeSwitcher::normalize_aarrggbb(const QString& s) {
    QString str = s.trimmed();
    if (str.startsWith('#')) {
        str = str.mid(1);
    }

    if (str.size() == 3) {
        const QChar r = str.at(0), g = str.at(1), b = str.at(2);
        str = QString() + r + r + g + g + b + b;
    }
    else if (str.size() == 4) {
        const QChar a = str.at(0), r = str.at(1), g = str.at(2), b = str.at(3);
        str = QString() + a + a + r + r + g + g + b + b;
    }
    else if (str.size() == 6) {
        str = QStringLiteral("ff") + str;
    }
    else if (str.size() != 8) {
        return {};
    }

    bool ok = false;
    str.toUInt(&ok, 16);
    if (!ok) {
        return {};
    }
    return QStringLiteral("#") + str.toLower();
}

ThemeSwitcher::ThemeSwitcher(GeneralConfig* config, QObject* parent)
    : QObject(parent), config_(config) {
    reload_from_config();
}

ThemeSwitcher::~ThemeSwitcher() = default;

QQuickWindow* ThemeSwitcher::window() const {
    return window_;
}

QString ThemeSwitcher::name_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).name;
}

QString ThemeSwitcher::bg_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).bg;
}

QString ThemeSwitcher::bg_input_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).bg_input;
}

QString ThemeSwitcher::fg_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).fg;
}

QString ThemeSwitcher::fg_dim_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).fg_dim;
}

QString ThemeSwitcher::border_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).border;
}

QString ThemeSwitcher::selection_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).selection;
}

QString ThemeSwitcher::accent_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).accent;
}

QString ThemeSwitcher::status_bar_bg_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).status_bar_bg;
}

QString ThemeSwitcher::status_bar_fg_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).status_bar_fg;
}

QString ThemeSwitcher::status_bar_pill_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return {};
    }
    return all_rows_.at(visible_.at(visible_row)).status_bar_pill;
}

bool ThemeSwitcher::is_current_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return false;
    }
    return all_rows_.at(visible_.at(visible_row)).name == current_theme_;
}

bool ThemeSwitcher::is_hovered_at(int visible_row) const {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return false;
    }
    return all_rows_.at(visible_.at(visible_row)).name == previewed_theme_;
}

void ThemeSwitcher::set_search_text(const QString& text) {
    const QString t = text.trimmed();
    if (t == search_text_) {
        return;
    }
    search_text_ = t;
    rebuild_index();
    emit searchTextChanged();
}

void ThemeSwitcher::hover_row(int visible_row) {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        unhover_row();
        return;
    }
    const QString name = all_rows_.at(visible_.at(visible_row)).name;
    if (name == previewed_theme_) {
        return;
    }
    previewed_theme_ = name;
    emit previewedThemeChanged();
}

void ThemeSwitcher::unhover_row() {
    if (previewed_theme_.isEmpty()) {
        return;
    }
    previewed_theme_.clear();
    emit previewedThemeChanged();
}

void ThemeSwitcher::apply_row(int visible_row) {
    if (visible_row < 0 || visible_row >= visible_.size()) {
        return;
    }
    const QString name = all_rows_.at(visible_.at(visible_row)).name;
    if (!write_theme(name)) {
        emit applyFailed(QStringLiteral("Could not write theme to config"));
        return;
    }
    current_theme_ = name;
    if (config_) {
        config_->reload();
    }
    emit changed();
    emit themeApplied(name);
}

void ThemeSwitcher::reload_from_config() {
    current_theme_ = config_ ? config_->theme() : QStringLiteral("default");
    rebuild_index();
}

void ThemeSwitcher::rebuild_index() {
    all_rows_.clear();
    visible_.clear();

    if (config_) {
        const QStringList names = config_->theme_names();
        for (const QString& name : names) {
            add_row(name);
        }
    }

    const QString needle = search_text_.toLower();
    for (int i = 0; i < all_rows_.size(); ++i) {
        if (needle.isEmpty() || all_rows_.at(i).name.toLower().contains(needle)) {
            visible_.append(i);
        }
    }
    emit changed();
}

void ThemeSwitcher::add_row(const QString& name) {
    if (!config_) {
        return;
    }
    const QVariantMap palette = config_->theme_colors(name);
    if (palette.isEmpty()) {
        return;
    }

    auto color_of = [&palette](const QString& key) {
        return normalize_aarrggbb(palette.value(key).value<QColor>().name(QColor::HexArgb));
    };

    Row r;
    r.name = name;
    r.bg = color_of(QStringLiteral("bg"));
    r.bg_input = color_of(QStringLiteral("bg_input"));
    r.fg = color_of(QStringLiteral("fg"));
    r.fg_dim = color_of(QStringLiteral("fg_dim"));
    r.border = color_of(QStringLiteral("border"));
    r.selection = color_of(QStringLiteral("selection"));
    r.accent = color_of(QStringLiteral("accent"));
    r.status_bar_bg = color_of(QStringLiteral("status_bar_bg"));
    r.status_bar_fg = color_of(QStringLiteral("status_bar_fg"));
    r.status_bar_pill = color_of(QStringLiteral("status_bar_pill"));
    all_rows_.append(r);
}

bool ThemeSwitcher::write_theme(const QString& name) {
    const QString path = config_path();
    QFile in(path);
    if (!in.open(QIODevice::ReadOnly)) {
        return false;
    }
    QJsonObject root = QJsonDocument::fromJson(in.readAll()).object();
    in.close();

    root.insert(QStringLiteral("theme"), name);

    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly)) {
        return false;
    }
    out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return out.commit();
}

void ThemeSwitcher::ensure_window() {
    if (window_) {
        return;
    }

    engine_ = new QQmlApplicationEngine(this);
    engine_->rootContext()->setContextProperty("picker", this);
    engine_->rootContext()->setContextProperty("theme", config_);

    engine_->loadFromModule(QStringLiteral("ahoiplankQml"),
                            QStringLiteral("ThemeSwitcher"));

    if (engine_->rootObjects().isEmpty()) {
        qWarning() << "theme picker: failed to load ThemeSwitcher.qml";
        delete engine_;
        engine_ = nullptr;
        return;
    }

    QQuickWindow* w = qobject_cast<QQuickWindow*>(engine_->rootObjects().constFirst());
    if (!w) {
        qWarning() << "theme picker: root object is not a QQuickWindow";
        delete engine_;
        engine_ = nullptr;
        return;
    }
    window_ = w;

    auto* layer = LayerShellQt::Window::get(w);
    if (layer) {
        layer->setScope(QStringLiteral("ahoiplank-theme-picker"));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setKeyboardInteractivity(
            LayerShellQt::Window::KeyboardInteractivityExclusive);
        layer->setAnchors({});
        layer->setExclusiveZone(-1);
    }

    QObject::connect(w, &QObject::destroyed, this, [this]() {
        window_ = nullptr;
        engine_ = nullptr;
    });
}

void ThemeSwitcher::show() {
    ensure_window();
    if (!window_) {
        return;
    }
    reload_from_config();
    window_->show();
}

void ThemeSwitcher::requestActivate() {
    ensure_window();
    if (!window_) {
        return;
    }
    window_->requestActivate();
}

void ThemeSwitcher::close() {
    if (window_) {
        window_->close();
    }
}
