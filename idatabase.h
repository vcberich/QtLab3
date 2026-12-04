#ifndef IDATABASE_H
#define IDATABASE_H

#include <QObject>
#include <QSqlDatabase>
#include <QString>

// 数据库访问单例：整个程序共用同一个 SQLite 连接。
// 用法：先 IDatabase::instance()->openDatabase()，之后各处都通过 instance() 访问。
class IDatabase
{
public:
    // 单例入口
    static IDatabase *instance();

    // 连接数据库，成功返回 true；失败时 lastError() 里有原因
    bool openDatabase();
    void closeDatabase();

    // 校验用户名和密码；成功时可以通过 fullName 取回用户全名
    bool checkUser(const QString &userName, const QString &password, QString *fullName = nullptr);

    QString lastError() const { return m_lastError; }
    QString databasePath() const { return m_dbPath; }
    bool isOpen() const { return m_db.isOpen(); }

    // 给 QSqlTableModel / QSqlQuery 用的连接
    QSqlDatabase database() const { return m_db; }

private:
    IDatabase() = default;
    ~IDatabase();
    IDatabase(const IDatabase &) = delete;
    IDatabase &operator=(const IDatabase &) = delete;

    // 在“当前工作目录 / 可执行文件目录及往上若干层”里找 .db 文件
    QString locateDatabaseFile() const;

    QSqlDatabase m_db;
    QString m_dbPath;
    QString m_lastError;
};

#endif // IDATABASE_H
