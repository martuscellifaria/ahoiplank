#pragma once
#include "Entry.h"
#include "EntrySource.h"

class ProjectsSource : public EntrySource {
public:
    ProjectsSource();
    QVector<Entry> load() override;
private:
    static QVector<Entry> loaded_projects_;
public:
    static void refresh_cache();

};
