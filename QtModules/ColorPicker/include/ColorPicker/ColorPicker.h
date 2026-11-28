#pragma once

#include <QColor>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVector>

class GeneralConfig;
class QQmlApplicationEngine;
class QQuickWindow;

class ColorPicker : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString searchText READ search_text WRITE set_search_text NOTIFY searchTextChanged)
    Q_PROPERTY(QString previewedKey READ previewed_key NOTIFY previewedKeyChanged)
    Q_PROPERTY(QString theme READ theme NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    explicit ColorPicker(GeneralConfig* config, QObject* parent = nullptr);

    QString search_text() const { return search_text_; }
    QString previewed_key() const { return previewed_key_; }
    QString theme() const { return theme_; }
    int count() const { return static_cast<int>(visible_.size()); }

    Q_INVOKABLE QString key_at(int visible_row) const;
    Q_INVOKABLE QString value_at(int visible_row) const;
    Q_INVOKABLE bool dirty_at(int visible_row) const;
    Q_INVOKABLE bool hovered_at(int visible_row) const;

    Q_INVOKABLE void set_search_text(const QString& text);
    Q_INVOKABLE void hover_row(int visible_row);
    Q_INVOKABLE void unhover_row();
    Q_INVOKABLE void set_color(int visible_row, const QString& aarrggbb);
    Q_INVOKABLE void reset_row(int visible_row);
    Q_INVOKABLE bool save();

    Q_INVOKABLE QString color_for(const QString& key) const;

    void show();
    void requestActivate();
    QQuickWindow* window() const { return window_; }

signals:
    void changed();
    void searchTextChanged();
    void previewedKeyChanged();
    void saveFailed(const QString& reason);
    void saved();
    void windowClosed();

private:
    struct Row {
        QString key;
        QString original;
        QString value;
    };

    void ensure_window();
    void load_from_disk();
    void rebuild_index();
    QString resolve_theme_color(const QString& key) const;
    void write_config(const QJsonObject& root);

    static QString normalize_aarrggbb(const QString& s);

    GeneralConfig* config_ = nullptr;
    QQuickWindow* window_ = nullptr;
    QQmlApplicationEngine* engine_ = nullptr;

    QString theme_ = QStringLiteral("default");
    QString search_text_;
    QString previewed_key_;

    QVector<Row> all_rows_;
    QVector<int> visible_;
};
