#include "masterview.h"
#include "idatabase.h"

#include <QApplication>
#include <QFile>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 加载全局样式表
    QFile styleFile(QStringLiteral(":/style.qss"));
    if (styleFile.open(QIODevice::ReadOnly | QIODevice::Text))
        a.setStyleSheet(QString::fromUtf8(styleFile.readAll()));

    // 先把数据库连上：连不上就直接给出明确提示并退出，
    // 否则后面的登录、患者列表等功能都会莫名其妙地失效
    if (!IDatabase::instance()->openDatabase()) {
        QMessageBox::critical(nullptr,
                              QStringLiteral("数据库连接失败"),
                              QStringLiteral("无法连接数据库：\n%1")
                                  .arg(IDatabase::instance()->lastError()));
        return 1;
    }

    int ret = 0;
    {
        // 窗口放在作用域里：先销毁窗口（连同它的 QSqlTableModel），再关数据库连接
        MasterView w;
        w.show();
        ret = QApplication::exec();
    }

    IDatabase::instance()->closeDatabase();
    return ret;
}
