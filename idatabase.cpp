#include "idatabase.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QDebug>

namespace {
const char *kDbFileName     = "lab4A.db";   // 数据库文件名
const char *kConnectionName = "hospital";   // 连接名，避免和默认连接冲突
}

IDatabase *IDatabase::instance()
{
    // C++11 起，局部静态变量的初始化是线程安全的，而且只会构造一次
    static IDatabase inst;
    return &inst;
}

IDatabase::~IDatabase()
{
    closeDatabase();
}

QString IDatabase::locateDatabaseFile() const
{
    // ① 先看当前工作目录
    QDir cwd = QDir::current();
    const QString inCwd = cwd.absoluteFilePath(QString::fromLatin1(kDbFileName));
    if (QFile::exists(inCwd))
        return inCwd;

    // ② 再看可执行文件所在目录，并逐级往上找
    //    （Qt Creator 从 build 目录启动程序，数据库通常放在工程源码目录里）
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; ++i) {
        const QString candidate = dir.absoluteFilePath(QString::fromLatin1(kDbFileName));
        if (QFile::exists(candidate))
            return candidate;
        if (!dir.cdUp())
            break;
    }

    return QString();
}

bool IDatabase::openDatabase()
{
    if (m_db.isOpen())
        return true;

    m_lastError.clear();

    m_dbPath = locateDatabaseFile();
    if (m_dbPath.isEmpty()) {
        m_lastError = QStringLiteral("找不到数据库文件 %1").arg(QString::fromLatin1(kDbFileName));
        return false;
    }

    const QString connName = QString::fromLatin1(kConnectionName);
    if (QSqlDatabase::contains(connName))
        m_db = QSqlDatabase::database(connName);
    else
        m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connName);

    m_db.setDatabaseName(m_dbPath);

    if (!m_db.open()) {
        m_lastError = m_db.lastError().text();
        return false;
    }

    // 验证一下：库里确实有实验要求的表，避免连上一个空文件还以为成功
    QSqlQuery query(m_db);
    if (!query.exec(QStringLiteral("SELECT name FROM sqlite_master "
                                   "WHERE type='table' AND name='User'"))) {
        m_lastError = query.lastError().text();
        return false;
    }
    if (!query.next()) {
        m_lastError = QStringLiteral("数据库里没有 User 表，可能选错了文件");
        m_db.close();
        return false;
    }

    qDebug() << "数据库连接成功:" << m_dbPath;
    return true;
}

void IDatabase::closeDatabase()
{
    if (m_db.isOpen())
        m_db.close();
}

bool IDatabase::checkUser(const QString &userName, const QString &password,
                          QString *fullName, QString *userId)
{
    m_lastError.clear();

    if (!m_db.isOpen()) {
        m_lastError = QStringLiteral("数据库尚未连接");
        return false;
    }

    // 用占位符绑定参数，避免拼接 SQL 带来的注入问题
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT ID, FULLNAME FROM User "
                                 "WHERE USERNAME = :u AND PASSWORD = :p"));
    query.bindValue(QStringLiteral(":u"), userName);
    query.bindValue(QStringLiteral(":p"), password);

    if (!query.exec()) {
        m_lastError = query.lastError().text();
        return false;
    }

    if (query.next()) {
        if (userId)
            *userId = query.value(0).toString();
        if (fullName)
            *fullName = query.value(1).toString();
        return true;
    }

    return false;    // 查询成功但没有匹配记录 → 用户名或密码错
}

void IDatabase::setCurrentUser(const QString &userId, const QString &fullName)
{
    m_currentUserId = userId;
    m_currentUserName = fullName;
}

void IDatabase::clearCurrentUser()
{
    m_currentUserId.clear();
    m_currentUserName.clear();
}

bool IDatabase::logEvent(const QString &event)
{
    if (!m_db.isOpen())
        return false;

    // History 表：ID(主键) / USER_ID / EVENT / TIMESTAMP
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(
        "INSERT INTO History (ID, USER_ID, EVENT, TIMESTAMP) "
        "VALUES (:id, :user, :event, :time)"));
    query.bindValue(QStringLiteral(":id"), QUuid::createUuid().toString(QUuid::WithoutBraces));
    query.bindValue(QStringLiteral(":user"), m_currentUserId);
    query.bindValue(QStringLiteral(":event"), event);
    query.bindValue(QStringLiteral(":time"),
                    QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));

    if (!query.exec()) {
        // 日志写失败不应该影响主流程，只记录下来
        qDebug() << "写操作日志失败:" << query.lastError().text();
        return false;
    }
    return true;
}
