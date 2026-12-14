#include "databasemanager.h"

#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStringList>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
    m_connectionName = QStringLiteral("dorm_monitor_%1")
                           .arg(reinterpret_cast<quintptr>(this), 0, 16);
}

DatabaseManager::~DatabaseManager()
{
    close();
}

QString DatabaseManager::defaultDatabasePath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (dir.isEmpty())
        dir = QDir::currentPath();
    QDir().mkpath(dir);
    return dir + QStringLiteral("/dormpower.db");
}

bool DatabaseManager::open(const QString &path, QString *error)
{
    if (m_open)
        close();

    m_path = path;
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(path);
    if (!db.open()) {
        if (error)
            *error = db.lastError().text();
        QSqlDatabase::removeDatabase(m_connectionName);
        return false;
    }

    m_open = true;
    if (!initSchema(error)) {
        close();
        return false;
    }
    return true;
}

void DatabaseManager::close()
{
    if (m_open) {
        {
            QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
            if (db.isOpen())
                db.close();
        }
        QSqlDatabase::removeDatabase(m_connectionName);
        m_open = false;
    }
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

bool DatabaseManager::initSchema(QString *error)
{
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS devices ("
            " device_id TEXT PRIMARY KEY,"
            " room TEXT NOT NULL,"
            " type TEXT DEFAULT 'meter',"
            " online INTEGER NOT NULL DEFAULT 0,"
            " last_seen INTEGER DEFAULT 0,"
            " created_at INTEGER,"
            " updated_at INTEGER)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS telemetry ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " device_id TEXT NOT NULL,"
            " room TEXT,"
            " ts INTEGER NOT NULL,"
            " voltage REAL, current REAL, power REAL, energy REAL)"),
        QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_telemetry_device_ts ON telemetry(device_id, ts)"),
        QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_telemetry_ts ON telemetry(ts)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS alarms ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " device_id TEXT NOT NULL,"
            " room TEXT,"
            " level TEXT NOT NULL,"
            " code TEXT NOT NULL,"
            " message TEXT,"
            " value REAL,"
            " threshold REAL,"
            " ts INTEGER NOT NULL,"
            " confirmed INTEGER NOT NULL DEFAULT 0,"
            " note TEXT DEFAULT '',"
            " closed INTEGER NOT NULL DEFAULT 0,"
            " confirmed_at INTEGER DEFAULT 0,"
            " closed_at INTEGER DEFAULT 0)"),
        QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_alarms_ts ON alarms(ts)"),
        QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_alarms_device ON alarms(device_id)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS commands ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " device_id TEXT NOT NULL,"
            " command TEXT NOT NULL,"
            " params TEXT,"
            " seq INTEGER NOT NULL,"
            " status TEXT NOT NULL DEFAULT 'sent',"
            " ts INTEGER NOT NULL,"
            " ack_ts INTEGER DEFAULT 0,"
            " result TEXT,"
            " error TEXT)"),
        QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_commands_device_seq ON commands(device_id, seq)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS logs ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " ts INTEGER NOT NULL,"
            " direction TEXT,"
            " device_id TEXT,"
            " raw TEXT,"
            " parsed_ok INTEGER DEFAULT 1)"),
        QStringLiteral(
            "CREATE INDEX IF NOT EXISTS idx_logs_ts ON logs(ts)")
    };

    QSqlDatabase db = database();
    for (const QString &sql : statements) {
        QSqlQuery query(db);
        if (!query.exec(sql)) {
            if (error)
                *error = query.lastError().text();
            return false;
        }
    }
    return true;
}
