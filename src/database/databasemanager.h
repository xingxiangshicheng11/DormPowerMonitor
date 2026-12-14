#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QString>

// 管理 SQLite 连接与建表。所有数据库读写统一在主线程通过本连接入口完成。
class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    bool open(const QString &path, QString *error = nullptr);
    void close();
    bool initSchema(QString *error = nullptr);

    QSqlDatabase database() const;
    bool isOpen() const { return m_open; }
    QString path() const { return m_path; }

    static QString defaultDatabasePath();

private:
    QString m_connectionName;
    QString m_path;
    bool m_open = false;
};

#endif // DATABASEMANAGER_H
