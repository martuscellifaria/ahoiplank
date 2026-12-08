#include "ProjectsSource.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QString>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <thread>
#include <vector>
#include <print>

ProjectsSource::ProjectsSource() {
    load();
}

static QString projects_cache_path() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
           + "/ahoiplank/projects.json";
}

QVector<Entry> ProjectsSource::loaded_projects_{};

static bool prune_name(const QString& name) {
    static constexpr std::array<std::string_view, 94> GIT_SKIP = {
        ".cache", ".local", ".local/share/Trash", ".config",
        ".var", ".var/app", ".flatpak", ".snap", ".steam", ".steamapps",
        ".local/share/Steam", ".local/share/lutris",
        ".mozilla", ".thunderbird", ".config/google-chrome",
        ".config/chromium", ".config/BraveSoftware", ".config/microsoft-edge",
        ".config/vivaldi", ".config/opera", ".oh-my-zsh",
        ".vscode", ".vscode-server", ".vscode-oss", ".config/Code",
        ".config/Code - OSS", ".config/VSCodium", ".config/JetBrains",
        ".config/sublime-text", ".config/gedit", ".config/emacs", ".emacs.d",
        ".idea", ".vs", ".atom", ".config/neovim",
        ".tmux", ".byobu", ".screen", ".gnupg", ".ssh",
        ".cargo", ".rustup", ".gradle", ".m2", ".ivy2", ".sbt",
        ".npm", ".nvm", ".yarn", ".pnpm-store", ".bun", ".deno",
        ".gem", ".bundle", ".rbenv", ".rvm", ".pyenv", ".pipx",
        ".conda", ".anaconda", ".julia", ".cabal", ".stack",
        ".ghcup", ".opam", ".mix", ".hex", ".composer", ".nuget",
        "node_modules", "target", "vendor", "venv", ".venv",
        "site-packages", "go/pkg", "__pycache__", ".pytest_cache",
        ".mypy_cache", ".ruff_cache", ".tox", ".nox", ".eggs",
        "dist", "build", "out", ".next", ".nuxt", ".svelte-kit",
        ".parcel-cache", ".turbo", ".cache-loader", "bower_components"
    };
    for (const auto& s : GIT_SKIP) {
        if (name == QString::fromStdString(static_cast<std::string>(s))) { 
            return true;
        }
    }
    return false;
}

static void scan_dir(const std::filesystem::path& root, std::vector<std::filesystem::path>& found, std::mutex& mtx) {
    std::error_code ec;
    if (std::filesystem::exists(root / ".git", ec)) {
        std::lock_guard<std::mutex> lock(mtx);
        found.emplace_back(root);
        return;
    }
    for (auto it = std::filesystem::recursive_directory_iterator(root,
                std::filesystem::directory_options::skip_permission_denied, ec);
         !ec && it != std::filesystem::recursive_directory_iterator();
         it.increment(ec)) {
        const auto& p = it->path();
        if (!it->is_directory(ec)) {
            continue;
        }

        if (std::filesystem::exists(p / ".git", ec)) {
            {
                std::lock_guard<std::mutex> lock(mtx);
                found.push_back(p);
            }
            it.disable_recursion_pending();
            continue;
        }
        if (prune_name(QString::fromStdString(p.filename().string()))) {
            it.disable_recursion_pending();
        }
    }
}



QVector<Entry> ProjectsSource::load() {
    if (loaded_projects_.empty()) {
        refresh_cache();
        return loaded_projects_;
    }
    QVector<Entry> fresh;
    if (read_cache_into(fresh)) {
        loaded_projects_ = std::move(fresh);
    }
    else {
        refresh_cache();
    }
    return loaded_projects_;
}

bool ProjectsSource::read_cache_into(QVector<Entry>& out) {
    QFile f(projects_cache_path());
    if (!f.open(QIODevice::ReadOnly)) {
        return false;
    }
    QJsonParseError perr{};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &perr);
    if (perr.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }
    const QJsonArray arr = doc.object().value("projects").toArray();
    out.clear();
    out.reserve(arr.size());
    for (const QJsonValue& v : arr) {
        const QJsonObject o = v.toObject();
        Entry e;
        e.name = o.value("name").toString();
        e.lower_name = e.name.toLower();
        e.id = o.value("path").toString();
        e.exec = e.id;
        e.comment = e.id;
        e.icon = o.value("icon").toString(QStringLiteral("folder"));
        if (!e.id.isEmpty()) {
            out.push_back(std::move(e));
        }
    }
    return true;
}

void ProjectsSource::refresh_cache() {
    loaded_projects_.clear();
    const QString cache_path = projects_cache_path();

    const QString home = QDir::homePath();
    if (home.isEmpty() || !QDir(home).exists()) {
        loaded_projects_.clear();
        return;
    }

    const QDir home_dir(home);
    QVector<std::filesystem::path> top;
    for (const QFileInfo& fi : home_dir.entryInfoList(
                QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden, QDir::Name)) {
        const auto p = std::filesystem::path(fi.absoluteFilePath().toStdString());
        std::error_code ec;

        if (fi.fileName().startsWith('.') || (!std::filesystem::exists(p / ".git", ec) && prune_name(fi.fileName()))) {
            continue;
        }
        top.append(std::filesystem::path(fi.absoluteFilePath().toStdString()));
    }
    if (top.isEmpty()) {
        loaded_projects_.clear();
    }

    std::vector<std::filesystem::path> found;
    std::mutex found_mtx;

    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    const unsigned nthreads = std::min<unsigned>(hw, 8u);

    std::size_t next = 0;
    std::mutex next_mtx;

    std::vector<std::thread> workers;
    workers.reserve(nthreads);
    for (unsigned t = 0; t < nthreads; ++t) {
        workers.emplace_back([&] {
            for (;;) {
                std::filesystem::path dir;
                {
                    std::lock_guard<std::mutex> lock(next_mtx);
                    if (next >= static_cast<std::size_t>(top.size())) { 
                        return;
                    }
                    dir = top[static_cast<int>(next++)];
                }
                scan_dir(dir, found, found_mtx);
            }
        });
    }
    for (auto& w : workers) {
        w.join();
    }
    std::sort(found.begin(), found.end());

    loaded_projects_.reserve(static_cast<int>(found.size()));
    for (const auto& p : found) {
        const QString path = QString::fromStdString(p.string());
        const QString name = QFileInfo(path).fileName();
        Entry e;
        e.name = name;
        e.lower_name = name.toLower();
        e.exec = path;
        e.id = path;
        e.comment = path;
        e.icon = QStringLiteral("folder");
        loaded_projects_.append(std::move(e));
    }

    QDir().mkpath(QFileInfo(cache_path).absolutePath());
    QJsonArray cache_arr;
    for (const auto& e : loaded_projects_) {
        QJsonObject o;
        o.insert("name", e.name);
        o.insert("path", e.id);
        o.insert("icon", e.icon);
        cache_arr.append(o);
    }
    QJsonObject cache_root;
    cache_root.insert("projects", cache_arr);

    QFile cf(cache_path);
    if (!cf.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        std::println(stderr, "projects: failed to open {} for writing ({})",
                     cache_path.toStdString(), cf.errorString().toStdString());
    }
    else {
        cf.write(QJsonDocument(cache_root).toJson(QJsonDocument::Indented));
        cf.close();
    }
}
