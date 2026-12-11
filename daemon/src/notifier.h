#pragma once

#include <QString>

class Notifier
{
public:
    virtual ~Notifier() = default;
    virtual bool notify(const QString &title, const QString &body, QString *error) = 0;
};

Notifier *createNotifier();
