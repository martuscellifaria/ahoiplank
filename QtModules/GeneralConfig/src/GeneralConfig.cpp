#include "GeneralConfig.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace {

QColor parse_color(const QString &s) {
    QString str = s.trimmed();
    if (str.startsWith('#')) {
        str = str.mid(1);
    }
    if (str.length() == 8) {
        bool ok = false;
        const uint rgba = str.toUInt(&ok, 16);
        if (ok) {
            return QColor(
                static_cast<int>((rgba >> 24) & 0xFFu),
                static_cast<int>((rgba >> 16) & 0xFFu),
                static_cast<int>((rgba >> 8) & 0xFFu),
                static_cast<int>(rgba & 0xFFu)
            );
        }
        return QColor();
    }
    return QColor(str.isEmpty() ? s : "#" + str);
}

QColor color_or(const QJsonObject &obj, const char *key, const QColor &fallback) {
    const QString s = obj.value(QLatin1String(key)).toString();
    if (s.isEmpty()) {
        return fallback;
    }
    const QColor c = parse_color(s);
    if (!c.isValid()) {
        return fallback;
    }
    return c;
}

int int_or(const QJsonObject &obj, const char *key, int fallback) {
    const auto v = obj.value(QLatin1String(key));
    if (!v.isDouble()) {
        return fallback;
    }
    return v.toInt();
}

QString string_or(const QJsonObject &obj, const char *key, const QString &fallback) {
    const auto v = obj.value(QLatin1String(key));
    if (!v.isString()) {
        return fallback;
    }
    return v.toString();
}

bool bool_or(const QJsonObject &obj, const char *key, bool fallback) {
    const auto v = obj.value(QLatin1String(key));
    if (v.isBool()) {
        return v.toBool();
    }
    if (v.isDouble()) {
        return v.toInt() != 0;
    }
    if (v.isString()) {
        const auto s = v.toString().trimmed().toLower();
        if (s == "true" || s == "1" || s == "yes" || s == "on") {
            return true;
        }
        if (s == "false" || s == "0" || s == "no" || s == "off") {
            return false;
        }
    }
    return fallback;
}

QString config_path() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + "/ahoiplank/config.json";
}

} // namespace

GeneralConfig::ThemePalette GeneralConfig::palette_default() {
    ThemePalette p;
    p.bg = QColor(QStringLiteral("#1f2335"));
    p.bg_input = QColor(QStringLiteral("#1a1b26"));
    p.fg = QColor(QStringLiteral("#c0caf5"));
    p.fg_dim = QColor(QStringLiteral("#a9b1d6"));
    p.border = QColor(QStringLiteral("#667dcfff"));
    p.selection = QColor(QStringLiteral("#247aa2f7"));
    p.accent = QColor(QStringLiteral("#f7768e"));
    p.status_bar_bg = QColor(QStringLiteral("#1a1b26"));
    p.status_bar_fg = QColor(QStringLiteral("#c0caf5"));
    p.status_bar_pill = QColor(QStringLiteral("#7dcfff"));
    return p;
}

GeneralConfig::ThemePalette GeneralConfig::palette_paperwhite() {
    ThemePalette p;
    p.bg = QColor(QStringLiteral("#fafafa"));
    p.bg_input = QColor(QStringLiteral("#ffffff"));
    p.fg = QColor(QStringLiteral("#333333"));
    p.fg_dim = QColor(QStringLiteral("#767676"));
    p.border = QColor(QStringLiteral("#d0d0d0ff"));
    p.selection = QColor(QStringLiteral("#e8e0c8f7"));
    p.accent = QColor(QStringLiteral("#b58900"));
    p.status_bar_bg = QColor(QStringLiteral("#f0f0f0"));
    p.status_bar_fg = QColor(QStringLiteral("#333333"));
    p.status_bar_pill = QColor(QStringLiteral("#000000"));
    return p;
}

GeneralConfig::ThemePalette GeneralConfig::palette_gruvbox() {
    ThemePalette p;
    p.bg = QColor(QStringLiteral("#282828"));
    p.bg_input = QColor(QStringLiteral("#1d2021"));
    p.fg = QColor(QStringLiteral("#ebdbb2"));
    p.fg_dim = QColor(QStringLiteral("#a89984"));
    p.border = QColor(QStringLiteral("#504945ff"));
    p.selection = QColor(QStringLiteral("#3c3836f7"));
    p.accent = QColor(QStringLiteral("#d79921"));
    p.status_bar_bg = QColor(QStringLiteral("#1d2021"));
    p.status_bar_fg = QColor(QStringLiteral("#ebdbb2"));
    p.status_bar_pill = QColor(QStringLiteral("#fabd2f"));
    return p;
}

const QHash<QString, GeneralConfig::ThemePalette> &GeneralConfig::builtin_themes() {
    static const QHash<QString, ThemePalette> themes = {
        { QStringLiteral("default"), palette_default() },
        { QStringLiteral("paperwhite"), palette_paperwhite() },
        { QStringLiteral("gruvbox"), palette_gruvbox() },
    };
    return themes;
}

const GeneralConfig::ThemePalette &GeneralConfig::default_palette() {
    return builtin_themes()[QStringLiteral("default")];
}

QString GeneralConfig::user_themes_dir() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + "/ahoiplank/themes";
}

void GeneralConfig::load_user_themes() {
    user_themes_.clear();

    QDir dir(user_themes_dir());
    if (!dir.exists()) {
        return;
    }

    const QStringList files = dir.entryList({ QStringLiteral("*.json") }, QDir::Files);
    for (const QString& file : files) {
        const QString base = QFileInfo(file).completeBaseName();
        if (base.isEmpty()) {
            continue;
        }

        QFile f(dir.filePath(file));
        if (!f.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
        f.close();

        const QJsonObject colors = root.value(QStringLiteral("colors")).toObject();
        if (colors.isEmpty()) {
            continue;
        }

        ThemePalette p = palette_default();
        p.bg = color_or(colors, "bg", p.bg);
        p.bg_input = color_or(colors, "bg_input", p.bg_input);
        p.fg = color_or(colors, "fg", p.fg);
        p.fg_dim = color_or(colors, "fg_dim", p.fg_dim);
        p.border = color_or(colors, "border", p.border);
        p.selection = color_or(colors, "selection", p.selection);
        p.accent = color_or(colors, "accent", p.accent);
        p.status_bar_bg = color_or(colors, "status_bar_bg", p.status_bar_bg);
        p.status_bar_fg = color_or(colors, "status_bar_fg", p.status_bar_fg);
        p.status_bar_pill = color_or(colors, "status_bar_pill", p.status_bar_pill);

        user_themes_.insert(QStringLiteral("user_") + base, p);
    }
}

bool GeneralConfig::resolve_theme(const QString& name, ThemePalette& out) const {
    if (name.startsWith(QStringLiteral("user_"))) {
        const auto it = user_themes_.find(name);
        if (it == user_themes_.end()) {
            return false;
        }
        out = it.value();
        return true;
    }
    const auto it = builtin_themes().find(name);
    if (it == builtin_themes().end()) {
        return false;
    }
    out = it.value();
    return true;
}

QStringList GeneralConfig::theme_names() const {
    QStringList names = builtin_themes().keys();
    for (auto it = user_themes_.constBegin(); it != user_themes_.constEnd(); ++it) {
        names.append(it.key());
    }
    names.sort();
    return names;
}

QVariantMap GeneralConfig::theme_colors(const QString& theme_name) const {
    QVariantMap m;
    ThemePalette p;
    if (!resolve_theme(theme_name, p)) {
        return m;
    }
    m.insert(QStringLiteral("bg"), p.bg);
    m.insert(QStringLiteral("bg_input"), p.bg_input);
    m.insert(QStringLiteral("fg"), p.fg);
    m.insert(QStringLiteral("fg_dim"), p.fg_dim);
    m.insert(QStringLiteral("border"), p.border);
    m.insert(QStringLiteral("selection"), p.selection);
    m.insert(QStringLiteral("accent"), p.accent);
    m.insert(QStringLiteral("status_bar_bg"), p.status_bar_bg);
    m.insert(QStringLiteral("status_bar_fg"), p.status_bar_fg);
    m.insert(QStringLiteral("status_bar_pill"), p.status_bar_pill);
    return m;
}

GeneralConfig::GeneralConfig(QObject *parent) : QObject(parent) {
    reload();
}

void GeneralConfig::reload() {
    load_user_themes();

    QColor bg { QStringLiteral("#1f2335") };
    QColor bg_input { QStringLiteral("#1a1b26") };
    QColor fg { QStringLiteral("#c0caf5") };
    QColor fg_dim { QStringLiteral("#a9b1d6") };
    QColor border { QStringLiteral("#667dcfff") };
    QColor selection { QStringLiteral("#247aa2f7") };
    QColor accent { QStringLiteral("#f7768e") };

    QString font_family { QStringLiteral("monospace") };
    int font_size_search { 18 };
    int font_size_title { 14 };
    int font_size_comment { 10 };
    bool font_bold { false };

    int radius_window { 14 };
    int radius_item { 8 };
    int border_width { 1 };

    int screen_width { 640 };
    int screen_height { 420 };
    int columns { 1 };
    QString vertical_position = "center";

    bool status_bar_visible { true };
    QString status_bar_position = "bottom";
    QColor status_bar_bg { QStringLiteral("#1a1b26") };
    QColor status_bar_fg { QStringLiteral("#c0caf5") };
    QColor status_bar_pill { QStringLiteral("#7dcfff") };
    int status_bar_height { 20 };
    int status_bar_gap { 12 };
    int status_bar_pill_padding { 14 };

    int layout_margin { 16 };
    int layout_spacing { 12 };
    int search_padding { 8 };

    int item_height { 44 };
    int item_padding { 12 };
    int icon_size { 24 };
    int icon_spacing { 10 };

    QString text_editor = "vim";
    QString terminal = "alacritty";
    QString status_bar_style = "tmux";

    QString chosen_theme = QStringLiteral("default");

    QFile f(config_path());
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
        if (!root.isEmpty()) {
            const QString theme_name = root.value(QStringLiteral("theme")).toString();
            if (!theme_name.isEmpty()) {
                ThemePalette p;
                if (resolve_theme(theme_name, p)) {
                    bg = p.bg;
                    bg_input = p.bg_input;
                    fg = p.fg;
                    fg_dim = p.fg_dim;
                    border = p.border;
                    selection = p.selection;
                    accent = p.accent;
                    status_bar_bg = p.status_bar_bg;
                    status_bar_fg = p.status_bar_fg;
                    status_bar_pill = p.status_bar_pill;
                    chosen_theme = theme_name;
                }
            }

            text_editor = string_or(root, "text_editor", text_editor);
            terminal = string_or(root, "terminal", terminal);

            const QJsonObject style = root.value(QStringLiteral("style")).toObject();
            const QJsonObject colors = style.value(QStringLiteral("colors")).toObject();

            bg = color_or(colors, "bg", bg);
            bg_input = color_or(colors, "bg_input", bg_input);
            fg = color_or(colors, "fg", fg);
            fg_dim = color_or(colors, "fg_dim", fg_dim);
            border = color_or(colors, "border", border);
            selection = color_or(colors, "selection", selection);
            accent = color_or(colors, "accent", accent);
            status_bar_bg = color_or(colors, "status_bar_bg", status_bar_bg);
            status_bar_fg = color_or(colors, "status_bar_fg", status_bar_fg);
            status_bar_pill = color_or(colors, "status_bar_pill", status_bar_pill);

            font_family = string_or(style, "font_family", font_family);
            font_size_search = int_or(style, "font_size_search", font_size_search);
            font_size_title = int_or(style, "font_size_title", font_size_title);
            font_size_comment = int_or(style, "font_size_comment", font_size_comment);
            font_bold = bool_or(style, "font_bold", font_bold);

            radius_window = int_or(style, "radius_window", radius_window);
            radius_item = int_or(style, "radius_item", radius_item);
            border_width = int_or(style, "border_width", border_width);

            screen_width = int_or(style, "screen_width", screen_width);
            screen_height = int_or(style, "screen_height", screen_height);

            status_bar_visible = bool_or(style, "status_bar_visible", status_bar_visible);
            status_bar_position = string_or(style, "status_bar_position", status_bar_position);
            status_bar_height = int_or(style, "status_bar_height", status_bar_height);
            status_bar_gap = int_or(style, "status_bar_gap", status_bar_gap);
            status_bar_pill_padding = int_or(style, "status_bar_pill_padding", status_bar_pill_padding);
            status_bar_style = string_or(style, "status_bar_style", status_bar_style);

            layout_margin = int_or(style, "layout_margin", layout_margin);
            layout_spacing = int_or(style, "layout_spacing", layout_spacing);
            search_padding = int_or(style, "search_padding", search_padding);

            item_height = int_or(style, "item_height", item_height);
            item_padding = int_or(style, "item_padding", item_padding);
            icon_size = int_or(style, "icon_size", icon_size);
            icon_spacing = int_or(style, "icon_spacing", icon_spacing);

            columns = int_or(style, "columns", columns);

            const QJsonValue vp = style.value(QStringLiteral("vertical_position"));
            if (vp.isString()) {
                vertical_position = vp.toString();
            }
            else if (vp.isDouble()) {
                vertical_position = QString::number(vp.toInt());
            }
        }
    }

    theme_ = chosen_theme;

    bg_ = bg;
    bg_input_ = bg_input;
    fg_ = fg;
    fg_dim_ = fg_dim;
    border_ = border;
    selection_ = selection;
    accent_ = accent;

    font_family_ = std::move(font_family);
    font_size_search_ = font_size_search;
    font_size_title_ = font_size_title;
    font_size_comment_ = font_size_comment;
    font_bold_ = font_bold;

    radius_window_ = radius_window;
    radius_item_ = radius_item;
    border_width_ = border_width;

    screen_width_ = screen_width;
    screen_height_ = screen_height;
    vertical_position_ = std::move(vertical_position);
    columns_ = columns;

    status_bar_visible_ = status_bar_visible;
    status_bar_position_ = std::move(status_bar_position);
    status_bar_bg_ = status_bar_bg;
    status_bar_fg_ = status_bar_fg;
    status_bar_pill_ = status_bar_pill;
    status_bar_height_ = status_bar_height;
    status_bar_gap_ = status_bar_gap;
    status_bar_pill_padding_ = status_bar_pill_padding;
    status_bar_style_ = std::move(status_bar_style);

    layout_margin_ = layout_margin;
    layout_spacing_ = layout_spacing;
    search_padding_ = search_padding;

    item_height_ = item_height;
    item_padding_ = item_padding;
    icon_size_ = icon_size;
    icon_spacing_ = icon_spacing;

    text_editor_ = std::move(text_editor);
    terminal_ = std::move(terminal);

    emit changed();
}

bool GeneralConfig::generate_config_dotfile() {
    const QString path = config_path();
    if (QFileInfo::exists(path)) {
        return false;
    }

    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) {
        return false;
    }

    const QJsonObject style {
        { QStringLiteral("font_family"), QStringLiteral("monospace") },
        { QStringLiteral("font_size_search"), 18 },
        { QStringLiteral("font_size_title"), 14 },
        { QStringLiteral("font_size_comment"), 10 },
        { QStringLiteral("font_bold"), false },
        { QStringLiteral("radius_window"), 14 },
        { QStringLiteral("radius_item"), 8 },
        { QStringLiteral("border_width"), 1 },
        { QStringLiteral("screen_width"), 640 },
        { QStringLiteral("screen_height"), 420 },
        { QStringLiteral("columns"), 1 },
        { QStringLiteral("vertical_position"), QStringLiteral("center") },
        { QStringLiteral("status_bar_visible"), true },
        { QStringLiteral("status_bar_position"), QStringLiteral("bottom") },
        { QStringLiteral("status_bar_height"), 20 },
        { QStringLiteral("status_bar_gap"), 12 },
        { QStringLiteral("status_bar_pill_padding"), 14 },
        { QStringLiteral("status_bar_style"), QStringLiteral("tmux") },
        { QStringLiteral("layout_margin"), 16 },
        { QStringLiteral("layout_spacing"), 12 },
        { QStringLiteral("search_padding"), 8 },
        { QStringLiteral("item_height"), 44 },
        { QStringLiteral("item_padding"), 12 },
        { QStringLiteral("icon_size"), 24 },
        { QStringLiteral("icon_spacing"), 10 }
    };

    const QJsonObject root {
        { QStringLiteral("theme"), QStringLiteral("default") },
        { QStringLiteral("text_editor"), QStringLiteral("vim") },
        { QStringLiteral("terminal"), QStringLiteral("alacritty")},
        { QStringLiteral("style"), style }
    };

    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    }
    return true;
}
