#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVector>

class QQmlApplicationEngine;
class QQuickWindow;
class GeneralConfig;

class ThemeSwitcher : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString searchText READ search_text WRITE set_search_text NOTIFY searchTextChanged)
    Q_PROPERTY(QString previewedTheme READ previewed_theme NOTIFY previewedThemeChanged)
    Q_PROPERTY(QString currentTheme READ current_theme NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    explicit ThemeSwitcher(GeneralConfig* config, QObject* parent = nullptr);
    ~ThemeSwitcher() override;
    ThemeSwitcher(const ThemeSwitcher&) = delete;
    ThemeSwitcher& operator=(const ThemeSwitcher&) = delete;
    ThemeSwitcher(ThemeSwitcher&&) noexcept = delete;
    ThemeSwitcher& operator=(ThemeSwitcher&&) noexcept = delete;

    QString search_text() const { return search_text_; }
    QString previewed_theme() const { return previewed_theme_; }
    QString current_theme() const { return current_theme_; }
    int count() const { return static_cast<int>(visible_.size()); }

    Q_INVOKABLE QString name_at(int visible_row) const;
    Q_INVOKABLE QString bg_at(int visible_row) const;
    Q_INVOKABLE QString bg_input_at(int visible_row) const;
    Q_INVOKABLE QString fg_at(int visible_row) const;
    Q_INVOKABLE QString fg_dim_at(int visible_row) const;
    Q_INVOKABLE QString border_at(int visible_row) const;
    Q_INVOKABLE QString selection_at(int visible_row) const;
    Q_INVOKABLE QString accent_at(int visible_row) const;
    Q_INVOKABLE QString status_bar_bg_at(int visible_row) const;
    Q_INVOKABLE QString status_bar_fg_at(int visible_row) const;
    Q_INVOKABLE QString status_bar_pill_at(int visible_row) const;
    Q_INVOKABLE bool is_current_at(int visible_row) const;
    Q_INVOKABLE bool is_hovered_at(int visible_row) const;

    Q_INVOKABLE void set_search_text(const QString& text);
    Q_INVOKABLE void hover_row(int visible_row);
    Q_INVOKABLE void unhover_row();
    Q_INVOKABLE void apply_row(int visible_row);
    Q_INVOKABLE void close();

    Q_INVOKABLE void show();
    Q_INVOKABLE void requestActivate();

    QQuickWindow* window() const;

signals:
    void changed();
    void searchTextChanged();
    void previewedThemeChanged();
    void themeApplied(const QString& name);
    void applyFailed(const QString& reason);

private:
    struct Row {
        QString name;
        QString bg;
        QString bg_input;
        QString fg;
        QString fg_dim;
        QString border;
        QString selection;
        QString accent;
        QString status_bar_bg;
        QString status_bar_fg;
        QString status_bar_pill;
    };

    void ensure_window();
    void reload_from_config();
    void rebuild_index();
    void add_row(const QString& name);
    bool write_theme(const QString& name);

    static QString normalize_aarrggbb(const QString& s);
    static QString config_path();

    GeneralConfig* config_ = nullptr;
    QPointer<QQuickWindow> window_;
    QPointer<QQmlApplicationEngine> engine_;

    QString current_theme_ = QStringLiteral("default");
    QString search_text_;
    QString previewed_theme_;

    QVector<Row> all_rows_;
    QVector<int> visible_;
};
