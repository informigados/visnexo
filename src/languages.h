#pragma once
#include <QTranslator>
#include <QJsonObject>

class Languages final : public QTranslator {
    Q_OBJECT
    Q_PROPERTY(int index READ index NOTIFY changed)
    Q_PROPERTY(QString code READ code NOTIFY changed)
    Q_PROPERTY(QStringList names READ names CONSTANT)
public:
    explicit Languages(QObject *parent);
    int index() const { return active; }
    QString code() const { return codes.at(active); }
    QStringList names() const { return labels; }
    Q_INVOKABLE bool select(int index);
    bool isEmpty() const override { return false; }
    QString translate(const char *, const char *source, const char *, int) const override;
signals:
    void changed();
private:
    int active=0;
    QStringList codes, labels;
    QList<QJsonObject> catalogs;
};
